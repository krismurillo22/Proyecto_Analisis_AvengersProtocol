import { useEffect, useRef, useState } from 'react';
import { heroes, skills } from './data';
import type {
    Hero,
    Method,
    Result,
    ExecutionStep
} from '../contracts';
import './set-cover.css';

type Input = {
    heroes: Hero[];
    required: string[];
};

const API_URL = 'http://127.0.0.1:3001/api/solve';

// Small case where Greedy is not optimal (3 heroes vs 2).
const trapSkills = [
    'Vuelo', 'Energía', 'Fuerza',
    'Combate', 'Tecnología', 'Defensa'
];

const trapTeam: Record<string, string[]> = {
    th: ['Vuelo', 'Energía', 'Fuerza', 'Combate'],
    im: ['Vuelo', 'Energía', 'Tecnología'],
    ca: ['Fuerza', 'Combate', 'Defensa']
};

const trapHeroes: Hero[] = heroes
    .filter(h => h.id in trapTeam)
    .map(h => ({ ...h, skills: trapTeam[h.id] }));

// Names shown for each method.
const methodNames: Record<Method, string> = {
    exact: 'FUERZA BRUTA',
    approximate: 'GREEDY',
    own: 'MI ALGORITMO',
    iterative: 'ITERATIVO'
};

const labels: Record<string, string> = {
    start: 'INICIO',
    evaluate: 'EVALUANDO',
    reject: 'RECHAZADO',
    new_best: 'NUEVO MEJOR EQUIPO',
    accept: 'RECLUTADO',
    finish: 'FINALIZADO'
};

// Execute the real C++ algorithm through the API.
async function solveSetCover(
    input: Input,
    method: Method,
    signal: AbortSignal
): Promise<Result<'set-cover'>> {

    const response = await fetch(API_URL, {
        method: 'POST',
        headers: {
            'Content-Type': 'application/json'
        },
        body: JSON.stringify({
            problem: 'set-cover',
            method,
            input
        }),
        signal
    });

    if (!response.ok) {
        throw new Error(
            `Error del servidor (${response.status})`
        );
    }

    const result: Result<'set-cover'> =
        await response.json();

    if (result.status === 'limit') {
        throw new Error(
            'Se superó el límite permitido.'
        );
    }

    // An impossible mission is a valid answer.
    if (!['success', 'infeasible'].includes(result.status)) {
        throw new Error(
            'No se pudo resolver el problema.'
        );
    }

    return result;
}

export function SetCover() {

    const [roster, setRoster] = useState<Hero[]>(heroes);
    const [universe, setUniverse] = useState(skills);
    const [required, setRequired] = useState(skills);

    const [method, setMethod] =
        useState<Method | 'compare'>('compare');

    const [results, setResults] =
        useState<Result<'set-cover'>[]>([]);

    const [step, setStep] = useState(0);
    const [playing, setPlaying] = useState(false);
    const [speed, setSpeed] = useState(1);

    const [loading, setLoading] = useState(false);
    const [error, setError] = useState('');

    const requestRef =
        useRef<AbortController | null>(null);

    const max = Math.max(
        0,
        ...results.map(r => r.steps.length)
    );

    // Animation playback.
    useEffect(() => {
        if (!playing || step >= max) return;

        const timer = setTimeout(() => {
            setStep(step + 1);

            if (step + 1 >= max) {
                setPlaying(false);
            }
        }, 800 / speed);

        return () => clearTimeout(timer);

    }, [playing, step, max, speed]);

    // Cancel pending requests when leaving the module.
    useEffect(() => {
        return () => requestRef.current?.abort();
    }, []);

    function clear() {
        requestRef.current?.abort();
        requestRef.current = null;

        setPlaying(false);
        setResults([]);
        setStep(0);
        setError('');
        setLoading(false);
    }

    function loadScenario(team: Hero[], mission: string[]) {
        clear();
        setRoster(team);
        setUniverse(mission);
        setRequired(mission);
    }

    function toggleRequired(skill: string) {
        clear();

        // Keep the original order of the universe.
        setRequired(old => universe.filter(s =>
            s === skill ? !old.includes(s) : old.includes(s)
        ));
    }

    function toggleHeroSkill(heroId: string, skill: string) {
        clear();

        setRoster(old => old.map(h =>
            h.id !== heroId
                ? h
                : {
                    ...h,
                    skills: h.skills.includes(skill)
                        ? h.skills.filter(s => s !== skill)
                        : [...h.skills, skill]
                  }
        ));
    }

    // Run the selected algorithms.
    async function run() {
        clear();

        const controller = new AbortController();
        requestRef.current = controller;

        setLoading(true);

        const methods: Method[] =
            method === 'compare'
                ? ['exact', 'approximate', 'own']
                : [method];

        try {
            const responses: Result<'set-cover'>[] = [];

            // Every method receives the same instance.
            for (const selectedMethod of methods) {
                responses.push(await solveSetCover(
                    { heroes: roster, required },
                    selectedMethod,
                    controller.signal
                ));
            }

            if (controller.signal.aborted) return;

            setResults(responses);
            setPlaying(true);

        } catch (err) {
            if (controller.signal.aborted) return;

            setError(
                err instanceof Error
                    ? err.message
                    : 'Error de comunicación con C++'
            );

        } finally {
            if (requestRef.current === controller) {
                setLoading(false);
                requestRef.current = null;
            }
        }
    }

    function currentEvent(
        result?: Result<'set-cover'>
    ): ExecutionStep | undefined {

        if (!result || step === 0) return undefined;

        return result.steps[
            Math.min(step, result.steps.length) - 1
        ];
    }

    function teamNames(ids: string[]) {
        return ids
            .map(id => roster.find(h => h.id === id)?.name)
            .join(', ') || 'Sin selección';
    }

    const exactResult = results.find(
        r => r.method === 'exact'
    );

    const approximateResult = results.find(
        r => r.method === 'approximate'
    );

    const ownResult = results.find(
        r => r.method === 'own'
    );

    // The matrix follows Greedy when several methods run.
    const focus = approximateResult ?? ownResult ?? exactResult;
    const focusEvent = currentEvent(focus);
    const covered = focusEvent?.coveredSkills ?? [];

    const percent = required.length
        ? Math.round(100 * covered.length / required.length)
        : 100;

    const exactSize = exactResult?.objectiveValue ?? null;

    const approximateSize =
        approximateResult?.objectiveValue ?? null;

    const ownSize = ownResult?.objectiveValue ?? null;

    // Extra heroes compared with the optimum.
    function gap(size: number | null) {
        if (exactSize === null || size === null) return null;

        return {
            extra: size - exactSize,
            percent: exactSize > 0
                ? (size - exactSize) / exactSize * 100
                : 0
        };
    }

    const gaps = [
        { name: 'Greedy', value: gap(approximateSize) },
        { name: 'Mi algoritmo', value: gap(ownSize) }
    ].filter(g => g.value !== null);

    return (
        <div className="sc">

            <small>OPERACIÓN 03 / SET COVER</small>

            <h1 className="module-title">
                Ultimate Avengers Team
            </h1>

            <p>
                Cubre todas las habilidades críticas con el
                menor equipo posible.
            </p>

            <div className="sc-banner">
                MOTOR C++ · Ejecución real de fuerza bruta,
                Greedy Set Cover y mi algoritmo
                (habilidad más escasa primero).
            </div>

            <div className="sc-layout">

                {/* CONFIGURATION */}
                <section className="panel">

                    <small>REQUISITOS DE MISIÓN</small>

                    <div
                        className="sc-ring"
                        style={{
                            background:
                                `conic-gradient(#22c55e ${percent}%, #26384b 0)`
                        }}
                    >
                        <div>
                            <strong>{percent}%</strong>
                            <span>
                                {focus?.method === 'exact'
                                    ? 'Exacto'
                                    : focus?.method === 'own'
                                        ? 'Mi algoritmo'
                                        : 'Greedy'}
                            </span>
                        </div>
                    </div>

                    <p>
                        {covered.length} / {required.length}
                        {' '}habilidades
                    </p>

                    {universe.map(s => (
                        <label
                            key={s}
                            className={
                                'check ' +
                                (covered.includes(s)
                                    ? 'sc-covered'
                                    : '')
                            }
                        >
                            <input
                                type="checkbox"
                                checked={required.includes(s)}
                                onChange={() => toggleRequired(s)}
                            />
                            {s}
                            {covered.includes(s) && ' ✓'}
                        </label>
                    ))}

                    <label>
                        Método

                        <select
                            value={method}
                            onChange={e => {
                                clear();
                                setMethod(
                                    e.target.value as typeof method
                                );
                            }}
                        >
                            <option value="compare">
                                Comparación
                            </option>

                            <option value="exact">
                                Exacto
                            </option>

                            <option value="approximate">
                                Greedy
                            </option>

                            <option value="own">
                                Mi algoritmo
                            </option>
                        </select>
                    </label>

                    <button
                        onClick={() => loadScenario(heroes, skills)}
                    >
                        Restaurar misión
                    </button>

                    <button
                        onClick={() =>
                            loadScenario(trapHeroes, trapSkills)
                        }
                    >
                        Caso: Greedy no óptimo
                    </button>

                </section>

                {/* COVERAGE MATRIX */}
                <section className="panel sc-board">

                    <small>
                        MATRIZ TÁCTICA / CLIC EN UNA CELDA
                        PARA EDITARLA
                    </small>

                    <div className="sc-scroll">
                        <table>

                            <thead>
                                <tr>
                                    <th>Héroe</th>

                                    {required.map(s => (
                                        <th
                                            key={s}
                                            title={s}
                                            className={
                                                covered.includes(s)
                                                    ? 'sc-covered'
                                                    : ''
                                            }
                                        >
                                            {s.slice(0, 3)}
                                        </th>
                                    ))}

                                    <th title="Habilidades nuevas">
                                        Δ
                                    </th>
                                </tr>
                            </thead>

                            <tbody>
                                {roster.map(h => (
                                    <tr
                                        key={h.id}
                                        className={
                                            focusEvent?.ids.includes(h.id)
                                                ? 'sc-selected'
                                                : focusEvent?.candidateId === h.id
                                                    ? 'sc-candidate'
                                                    : ''
                                        }
                                    >
                                        <th>
                                            <span className="sc-hero">
                                                <img
                                                    src={`./art/${h.id}.svg`}
                                                    alt=""
                                                />
                                                {h.name}
                                            </span>
                                        </th>

                                        {required.map(s => {
                                            const has =
                                                h.skills.includes(s);

                                            return (
                                                <td
                                                    key={s}
                                                    className={has ? 'yes' : ''}
                                                >
                                                    <button
                                                        className="sc-cell"
                                                        aria-label={`${h.name}: ${s}`}
                                                        aria-pressed={has}
                                                        onClick={() =>
                                                            toggleHeroSkill(h.id, s)
                                                        }
                                                    >
                                                        {has ? '✓' : '—'}
                                                    </button>
                                                </td>
                                            );
                                        })}

                                        <td>
                                            {required.filter(s =>
                                                h.skills.includes(s) &&
                                                !covered.includes(s)
                                            ).length}
                                        </td>
                                    </tr>
                                ))}
                            </tbody>

                        </table>
                    </div>

                    {/* PLAYBACK CONTROLS */}
                    <div className="sc-controls">

                        <button disabled={loading} onClick={run}>
                            {loading
                                ? 'Calculando...'
                                : 'Ejecutar algoritmo'}
                        </button>

                        <button
                            disabled={!results.length || step >= max}
                            onClick={() => setPlaying(!playing)}
                        >
                            {playing ? 'Pausar' : 'Continuar'}
                        </button>

                        <button
                            disabled={!step}
                            onClick={() => {
                                setPlaying(false);
                                setStep(s => s - 1);
                            }}
                        >
                            Anterior
                        </button>

                        <button
                            disabled={step >= max}
                            onClick={() => {
                                setPlaying(false);
                                setStep(s => s + 1);
                            }}
                        >
                            Siguiente
                        </button>

                        <button onClick={clear}>
                            Reiniciar
                        </button>

                        <button
                            disabled={!results.length || step >= max}
                            onClick={() => {
                                setPlaying(false);
                                setStep(max);
                            }}
                        >
                            Ir al resultado
                        </button>

                        <label>
                            Velocidad

                            <select
                                value={speed}
                                onChange={e =>
                                    setSpeed(+e.target.value)
                                }
                            >
                                {[0.5, 1, 2, 4, 8].map(v => (
                                    <option key={v}>{v}</option>
                                ))}
                            </select>
                        </label>

                        <small>PASO {step} / {max}</small>

                    </div>

                    <progress max={max || 1} value={step}/>

                    {error && (
                        <p role="alert" style={{ color: '#ef4444' }}>
                            {error}
                        </p>
                    )}

                    {/* EXECUTION LOG */}
                    {results.length > 0 && (
                        <div className="sc-trace">

                            {results.map(r => {

                                const visible = r.steps.slice(0, step);

                                return (
                                    <div key={r.method}>

                                        <small>
                                            {methodNames[r.method]}
                                        </small>

                                        {visible
                                            .slice(-6)
                                            .reverse()
                                            .map((event, i) => (
                                                <p
                                                    key={visible.length - i}
                                                    className={`trace-${event.type}`}
                                                >
                                                    #{visible.length - i}
                                                    {' '}{event.message}
                                                </p>
                                            ))}

                                    </div>
                                );
                            })}

                        </div>
                    )}

                </section>

                {/* RESULTS */}
                <section className="panel sc-results">

                    <small>RESULTADOS / MOTOR C++</small>

                    {!results.length && (
                        <p>
                            {loading
                                ? 'Ejecutando algoritmos...'
                                : 'Esperando ejecución.'}
                        </p>
                    )}

                    {results.map(r => {

                        const event = currentEvent(r);
                        const ids = event?.ids ?? [];

                        const impossible =
                            event?.type === 'finish' &&
                            r.status === 'infeasible';

                        return (
                            <div key={r.method}>

                                <small>
                                    {methodNames[r.method]}
                                </small>

                                <p className={`trace-${event?.type ?? 'start'}`}>
                                    {labels[event?.type ?? ''] ??
                                        'EN ESPERA'}
                                </p>

                                <h2>
                                    {impossible
                                        ? 'Misión imposible'
                                        : `${ids.length} ${
                                            ids.length === 1
                                                ? 'héroe'
                                                : 'héroes'
                                          }`}
                                </h2>

                                <p>{teamNames(ids)}</p>

                                <p>
                                    Cobertura:{' '}
                                    {event?.coveredSkills?.length ?? 0}
                                    {' / '}{required.length}
                                </p>

                                <p>
                                    {r.method === 'exact'
                                        ? 'Llamadas recursivas: '
                                        : r.method === 'own'
                                            ? 'Revisiones: '
                                            : 'Héroes evaluados: '}
                                    {(event?.operations ?? 0)
                                        .toLocaleString()}
                                </p>

                                <p>
                                    Tiempo C++:{' '}
                                    {r.executionTimeMs?.toFixed(6)} ms
                                </p>

                            </div>
                        );
                    })}

                    {gaps.length > 0 && step >= max && (
                        <div>
                            <small>COMPARACIÓN CON EL ÓPTIMO</small>

                            {gaps.map(({ name, value }) => (
                                <p key={name}>
                                    {name}: +{value!.extra}
                                    {value!.extra === 1
                                        ? ' héroe'
                                        : ' héroes'}
                                    {' '}({value!.percent.toFixed(2)}%)
                                </p>
                            ))}
                        </div>
                    )}

                </section>

            </div>

        </div>
    );
}
