
import { useState } from 'react';
import './academic.css';

const names = {
    knapsack: 'Knapsack',
    tsp: 'TSP',
    'set-cover': 'Set Cover'
};

type Problem = keyof typeof names;

const alternatives: Record<Problem, string[]> = {
    knapsack: ['iterative'],
    tsp: ['iterative', 'approximate'],
    'set-cover': ['approximate']
};

type Row = {
    problem: Problem;
    size: number;
    skills: number;
    seed: number;
    repetition: number;
    method: string;
    time: number;
    objective: number;
    scenario: string;
};

function scenarioKey(row: Row) {
    return JSON.stringify([
        row.problem, row.size, row.skills, row.seed, row.repetition, row.scenario
    ]);
}

export function ComparativeAnalysis() {

    const [rows, setRows] = useState<Row[]>([]);
    const [error, setError] = useState('');
    const [filename, setFilename] = useState('');

    const [problem, setProblem] =
        useState<Problem>('knapsack');

    const filtered = rows.filter(
        r => r.problem === problem
    );

    const reference = new Map(
        filtered.filter(row => row.method === 'exact')
            .map(row => [scenarioKey(row), row])
    );
    const pairs = filtered.flatMap(alternative => {
        if (alternative.method === 'exact') return [];
        const exact = reference.get(scenarioKey(alternative));
        return exact ? [{ exact, alternative }] : [];
    });
    const iterative = problem === 'knapsack' || filtered.some(row => row.method === 'iterative');
    const mixed = iterative && filtered.some(row => row.method === 'approximate');
    const referenceName = iterative ? 'Recursivo' : 'Exacto';

    function methodName(method: string) {
        if (method === 'exact') return referenceName;
        return method === 'iterative' ? 'Iterativo' : 'Aproximado';
    }

    const max = Math.max(
        0.000001,
        ...filtered.map(r => r.time)
    );

    async function load(file: File) {

        try {

            const lines = (await file.text())
                .replace(/^\uFEFF/, '')
                .trim()
                .split(/\r?\n/);

            const header = lines.shift()
                ?.split(',')
                .map(v => v.trim()) ?? [];

            const required = [
                'problem',
                'seed',
                'repetition',
                'method'
            ];

            if (!required.every(c => header.includes(c))) {
                throw new Error('Encabezado CSV incorrecto.');
            }

            const data: Row[] = lines
                .filter(line => line.trim() !== '')
                .map(line => {

                    const cells = line.split(',');

                    if (cells.length !== header.length) {
                        throw new Error('Fila CSV inválida.');
                    }

                    const get = (key: string) =>
                        cells[header.indexOf(key)]?.trim() ?? '';

                    const p = get('problem');
                    const method = get('method');

                    if (
                        !Object.prototype.hasOwnProperty.call(
                            names, p
                        ) ||
                        (method !== 'exact' && !alternatives[p as Problem].includes(method))
                    ) {
                        throw new Error(
                            'Problema o método inválido.'
                        );
                    }

                    const feasible = get('feasible');

                    if (
                        header.includes('feasible') &&
                        !['1', 'true'].includes(
                            feasible.toLowerCase()
                        )
                    ) {
                        throw new Error(
                            'El CSV contiene soluciones no factibles.'
                        );
                    }

                    const values = [
                        get('n') || get('size'),
                        get('skills') || '0',
                        get('seed'),
                        get('repetition'),
                        get('elapsed_ms') || get('time_ms'),
                        get('objective_value') || get('objective')
                    ];

                    const nums = values.map(Number);

                    if (
                        values.some(v => v === '') ||
                        nums.some(v =>
                            !Number.isFinite(v) || v < 0
                        ) ||
                        nums.slice(0, 4).some(v =>
                            !Number.isSafeInteger(v)
                        ) ||
                        nums[0] < 1 ||
                        nums[3] < 1
                    ) {
                        throw new Error(
                            'Valores numéricos inválidos.'
                        );
                    }

                    return {
                        problem: p as Problem,
                        size: nums[0],
                        skills: nums[1],
                        seed: nums[2],
                        repetition: nums[3],
                        method,
                        time: nums[4],
                        objective: nums[5],
                        scenario: [
                            get('experiment'),
                            get('budget_ratio'),
                            get('budget')
                        ].join('|')
                    };
                });

            if (!data.length) {
                throw new Error('El CSV está vacío.');
            }

            const keys = data.map(row => scenarioKey(row) + row.method);

            if (new Set(keys).size !== keys.length) {
                throw new Error(
                    'El CSV contiene ejecuciones duplicadas.'
                );
            }

            setRows(data);
            setProblem(data[0].problem);
            setFilename(file.name);
            setError('');

        } catch (err) {

            setError(
                err instanceof Error
                    ? err.message
                    : String(err)
            );
        }
    }

    function gap(exact: Row, alternative: Row) {

        if (exact.objective === 0) {
            return alternative.objective === 0
                ? '0.00%'
                : 'N/D';
        }

        const difference =
            exact.problem === 'knapsack'
                ? exact.objective - alternative.objective
                : alternative.objective - exact.objective;

        return (
            difference / exact.objective * 100
        ).toFixed(2) + '%';
    }

    return (
        <section className="academic">

            <small>
                AVP / RESULTADOS EXPERIMENTALES
            </small>

            <h1 className="module-title">
                Comparative Analysis
            </h1>

            <p>
                Compara los tiempos de ejecución y la calidad
                de las soluciones de referencia y sus alternativas.
            </p>

            <div className="panel">

                <label>
                    Importar resultados CSV

                    <input
                        type="file"
                        accept=".csv"
                        onChange={e => {
                            const file = e.target.files?.[0];

                            if (file) void load(file);

                            e.target.value = '';
                        }}
                    />
                </label>

                {error && (
                    <p role="alert" style={{ color: '#ef4444' }}>
                        {error}
                    </p>
                )}

                <label>
                    Problema

                    <select
                        value={problem}
                        onChange={e =>
                            setProblem(e.target.value as Problem)
                        }
                    >
                        {Object.entries(names).map(([k, v]) => (
                            <option key={k} value={k}>
                                {v}
                            </option>
                        ))}
                    </select>
                </label>

                {filename && <p>Archivo: {filename}</p>}

                <p>
                    {filtered.length} ejecuciones importadas
                    {' · '}
                    {pairs.length} pares comparables
                </p>

                <button
                    disabled={!rows.length}
                    onClick={() => {
                        setRows([]);
                        setFilename('');
                        setError('');
                    }}
                >
                    Limpiar resultados
                </button>

            </div>

            <div className="panel">

                <small>TIEMPOS DE EJECUCIÓN / MS</small>

                {!filtered.length && (
                    <p>Sin resultados importados.</p>
                )}

                {filtered.map((r, i) => (

                    <div className="academic-bar" key={i}>

                        <span>
                            N={r.size} · R{r.repetition}
                            {' · '}
                            {methodName(r.method)}
                        </span>

                        <div>
                            <i style={{
                                width: `${r.time / max * 100}%`,
                                background:
                                    r.method === 'exact'
                                        ? '#00c8ff'
                                        : '#f59e0b'
                            }}/>
                        </div>

                        <span>{r.time} ms</span>

                    </div>

                ))}

            </div>

            <div className="panel academic-table">

                <small>CALIDAD DE SOLUCIÓN</small>

                {!pairs.length && (
                    <p>No hay pares comparables.</p>
                )}

                <table>

                    <thead>
                        <tr>
                            {[
                                'N',
                                'Semilla',
                                'Rep.',
                                referenceName,
                                mixed ? 'Alternativa' : iterative ? 'Iterativo' : 'Aprox.',
                                'Brecha %'
                            ].map(h => (
                                <th key={h}>{h}</th>
                            ))}
                        </tr>
                    </thead>

                    <tbody>

                        {pairs.map(({ exact, alternative }) => (
                            <tr key={scenarioKey(exact) + alternative.method}>
                                <td>{exact.size}</td>
                                <td>{exact.seed}</td>
                                <td>{exact.repetition}</td>
                                <td>{exact.objective}</td>
                                <td>
                                    {mixed && methodName(alternative.method) + ' · '}
                                    {alternative.objective}
                                </td>
                                <td>{gap(exact, alternative)}</td>
                            </tr>
                        ))}

                    </tbody>

                </table>

                <p>
                    Brecha relativa respecto a la solución óptima.
                </p>

            </div>

        </section>
    );
}
