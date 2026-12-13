
import express from 'express';
import cors from 'cors';
import { spawn } from 'node:child_process';
import { fileURLToPath } from 'node:url';
import path from 'node:path';
import fs from 'node:fs';

const app = express();
const PORT = 3001;

const __dirname = path.dirname(
    fileURLToPath(import.meta.url)
);

const enginePath = path.resolve(
    __dirname,
    '../algorithms/build/bin',
    process.platform === 'win32'
        ? 'avengers_engine.exe'
        : 'avengers_engine'
);

app.use(cors({
    origin: 'http://localhost:5173'
}));

app.use(express.json({ limit: '256kb' }));

// Execute the C++ engine.
function executeEngine(request) {
    return new Promise((resolve, reject) => {

        const child = spawn(enginePath, [], {
            windowsHide: true,
            shell: false
        });

        let output = '';
        let errors = '';

        const timeout = setTimeout(() => {
            child.kill();
            reject(new Error('Execution timeout'));
        }, 10000);

        child.stdout.setEncoding('utf8');
        child.stderr.setEncoding('utf8');

        child.stdout.on('data', data => {
            output += data;

            if (output.length > 16 * 1024 * 1024) {
                child.kill();
                reject(new Error('Output limit exceeded'));
            }
        });

        child.stderr.on('data', data => {
            errors += data;
        });

        child.on('error', error => {
            clearTimeout(timeout);
            reject(error);
        });

        child.stdin.on('error', error => {
            child.kill();
            reject(error);
        });

        child.on('close', code => {
            clearTimeout(timeout);

            if (code !== 0) {
                reject(new Error(
                    errors.trim() || 'C++ execution failed'
                ));
                return;
            }

            try {
                resolve(JSON.parse(output));
            } catch {
                reject(new Error('Invalid engine response'));
            }
        });

        child.stdin.end(
            JSON.stringify(request),
            'utf8'
        );
    });
}

// Verify engine availability.
app.get('/api/health', (req, res) => {
    const available = fs.existsSync(enginePath);

    res.status(available ? 200 : 503).json({
        status: available ? 'online' : 'offline',
        engine: available ? 'available' : 'missing',
        problems: ['knapsack', 'tsp', 'set-cover']
    });
});

// Validate a list of skill names.
function validSkills(skills) {
    return (
        Array.isArray(skills) &&
        skills.length <= 100 &&
        skills.every(s =>
            typeof s === 'string' &&
            s.trim() !== '' &&
            s.length <= 40
        )
    );
}

function validSetCover({ heroes, required }) {
    return (
        validSkills(required) &&
        Array.isArray(heroes) &&
        heroes.every(h =>
            h &&
            typeof h.id === 'string' &&
            h.id.trim() !== '' &&
            typeof h.name === 'string' &&
            validSkills(h.skills)
        ) &&
        new Set(heroes.map(h => h.id)).size === heroes.length
    );
}

function validTsp({ cities, startId }) {
    return (
        Array.isArray(cities) &&
        cities.length > 0 &&
        cities.every(city =>
            city &&
            typeof city.id === 'string' &&
            city.id.trim() !== '' &&
            city.id.length <= 128 &&
            typeof city.name === 'string' &&
            Number.isFinite(city.x) && Number.isFinite(city.y) &&
            Math.abs(city.x) <= Number.MAX_SAFE_INTEGER &&
            Math.abs(city.y) <= Number.MAX_SAFE_INTEGER
        ) &&
        new Set(cities.map(city => city.id)).size === cities.length &&
        cities.some(city => city.id === startId)
    );
}

// Shared endpoint for all algorithms.
app.post('/api/solve', async (req, res) => {

    const { problem, method, input } = req.body ?? {};

    if (
        !['knapsack', 'tsp', 'set-cover'].includes(problem) ||
        ((problem === 'knapsack' || problem === 'tsp') &&
            !['exact', 'iterative'].includes(method)) ||
        (problem === 'set-cover' &&
            !['exact', 'approximate', 'own'].includes(method)) ||
        !input
    ) {
        return res.status(400).json({
            status: 'error',
            message: 'Invalid problem, method or input'
        });
    }

    if (problem === 'tsp' && !validTsp(input)) {
        return res.status(400).json({
            status: 'error',
            message: 'Invalid TSP input'
        });
    }

    if (problem === 'set-cover' && !validSetCover(input)) {
        return res.status(400).json({
            status: 'error',
            message: 'Invalid set cover input'
        });
    }

    const { heroes, budget } = input;

    if (problem === 'knapsack' && (
        !Array.isArray(heroes) ||
        !Number.isInteger(budget) ||
        budget < 0 ||
        budget > 2147483647 ||
        heroes.some(h =>
            !h ||
            typeof h.id !== 'string' ||
            typeof h.name !== 'string' ||
            !Number.isInteger(h.cost) ||
            h.cost < 1 ||
            h.cost > 2147483647 ||
            !Number.isInteger(h.power) ||
            h.power < 0 ||
            h.power > 2147483647
        ) ||
        new Set(heroes.map(h => h.id)).size !== heroes.length ||
        heroes.some(h => !h.id.trim())
    )) {
        return res.status(400).json({
            status: 'error',
            message: 'Invalid knapsack input'
        });
    }

    try {
        const result = await executeEngine({
            problem,
            method,
            input
        });

        res.json(result);

    } catch (error) {
        console.error(error.message);

        res.status(500).json({
            status: 'error',
            message: 'Algorithm execution failed'
        });
    }
});

app.listen(PORT, '127.0.0.1', () => {
    console.log('================================');
    console.log(' AVENGERS PROTOCOL API');
    console.log('================================');
    console.log(`API: http://127.0.0.1:${PORT}`);
    console.log(
        `C++ Engine: ${
            fs.existsSync(enginePath)
                ? 'ONLINE'
                : 'NOT FOUND'
        }`
    );
    console.log('Available modules: Knapsack, TSP, Set Cover');
});
