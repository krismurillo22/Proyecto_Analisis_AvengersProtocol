
import { useEffect, useRef, useState } from 'react';
import { heroes } from './data';
import type {
    Hero,
    Method,
    Result,
    ExecutionStep
} from '../contracts';
import './knapsack.css';

type Input = {
    heroes: Hero[];
    budget: number;
};

const API_URL = 'http://127.0.0.1:3001/api/solve';

// Execute the real C++ algorithm through the API.
async function solveKnapsack(
    input: Input,
    method: Method,
    signal: AbortSignal
): Promise<Result<'knapsack'>> {

    const response = await fetch(API_URL, {
        method: 'POST',
        headers: {
            'Content-Type': 'application/json'
        },
        body: JSON.stringify({
            problem: 'knapsack',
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

    const result: Result<'knapsack'> =
        await response.json();

    if (result.status === 'limit') {
        throw new Error(
            'Se superó el límite de héroes permitido.'
        );
    }

    if (result.status !== 'success') {
        throw new Error(
            'No se pudo resolver el problema.'
        );
    }

    return result;
}

export function Knapsack() {

    const [budget, setBudget] = useState(90);

    const [roster, setRoster] =
        useState<Hero[]>(heroes);

    const [method, setMethod] =
        useState<Method | 'compare'>('compare');

    const [results, setResults] =
        useState<Result<'knapsack'>[]>([]);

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

    // Run the selected algorithms.
    async function run() {
        clear();

        const controller = new AbortController();
        requestRef.current = controller;

        setLoading(true);

        const input: Input = {
            heroes: roster,
            budget
        };

        const methods: Method[] =
            method === 'compare'
                ? ['exact', 'approximate']
                : [method];

        try {
            const responses: Result<'knapsack'>[] = [];

            // Execute sequentially to avoid simultaneous
            // algorithm measurements.
            for (const selectedMethod of methods) {
                const result = await solveKnapsack(
                    input,
                    selectedMethod,
                    controller.signal
                );

                responses.push(result);
            }

            if (controller.signal.aborted) return;

            setResults(responses);
            setStep(0);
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
        result: Result<'knapsack'>
    ): ExecutionStep | undefined {

        if (step === 0) return undefined;

        return result.steps[
            Math.min(step, result.steps.length) - 1
        ];
    }

    function active(result: Result<'knapsack'>) {
        return currentEvent(result)?.ids ?? [];
    }

    function eventLabel(event?: ExecutionStep) {
        switch (event?.type) {
            case 'start': return 'INICIO';
            case 'evaluate': return 'EVALUANDO';
            case 'reject': return 'RECHAZADO';
            case 'new_best': return 'NUEVO ÓPTIMO PARCIAL';
            case 'sort': return 'ORDENAMIENTO';
            case 'accept': return 'ACEPTADO';
            case 'compare': return 'COMPARANDO';
            case 'finish': return 'FINALIZADO';
            default: return 'EN ESPERA';
        }
    }

    function bestEvent(result: Result<'knapsack'>) {
        return result.steps
            .slice(0, step)
            .filter(event =>
                event.type === 'new_best' ||
                event.type === 'finish'
            )
            .at(-1);
    }

    function heroState(
        result: Result<'knapsack'>,
        heroId: string
    ) {
        const event = currentEvent(result);

        if (!event) return null;

        const selected = event.ids.includes(heroId);

        if (event.type === 'finish') {
            return selected
                ? { type: 'accept', label: 'SELECCIONADO' }
                : null;
        }

        if (event.candidateId === heroId) {
            return {
                type: event.type ?? 'evaluate',
                label: eventLabel(event)
            };
        }

        if (!selected) return null;

        if (result.method === 'exact') {
            return {
                type: event.type ?? 'evaluate',
                label: eventLabel(event)
            };
        }

        return {
            type: 'accept',
            label: 'SELECCIONADO'
        };
    }

    function cardState(heroId: string) {
        const states = results
            .map(result => heroState(result, heroId))
            .filter(state => state !== null);

        if (!states.length) return '';

        const types = new Set(
            states.map(state => state?.type)
        );

        if (types.size > 1) return 'state-mixed';

        return `state-${states[0]?.type}`;
    }


    const exactResult = results.find(
        r => r.method === 'exact'
    );

    const approximateResult = results.find(
        r => r.method === 'approximate'
    );

    const exactValue =
        exactResult?.objectiveValue ?? 0;

    const approximateValue =
        approximateResult?.objectiveValue ?? 0;

    const quality =
        exactValue > 0
            ? approximateValue / exactValue * 100
            : 100;

    return (
        <div className="kn">

            <small>OPERACIÓN 01 / 0–1 KNAPSACK</small>

            <h1 className="module-title">
                Avengers Recruitment
            </h1>

            <p>
                Forma el equipo más poderoso sin exceder
                los recursos disponibles.
            </p>

            <div className="kn-banner">
                MOTOR C++ · Ejecución real de fuerza bruta
                y Modified Greedy.
            </div>

            <div className="kn-layout">

                {/* CONFIGURATION */}
                <section className="panel kn-config">

                    <small>CONFIGURACIÓN</small>

                    <h2>{budget} créditos</h2>

                    <input
                        aria-label="Presupuesto"
                        type="range"
                        min="0"
                        max="250"
                        value={budget}
                        onChange={e => {
                            clear();
                            setBudget(+e.target.value);
                        }}
                    />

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
                                Aproximado
                            </option>
                        </select>
                    </label>

                    <p>{roster.length} candidatos</p>

                    <button onClick={() => {
                        clear();
                        setRoster(heroes);
                        setBudget(90);
                    }}>
                        Restaurar escenario
                    </button>

                    <p className="muted">
                        Modifica el presupuesto, costo y poder
                        de los héroes para crear nuevos escenarios.
                    </p>

                </section>

                {/* HERO ROSTER */}
                <section>

                    <div className="kn-roster">

                        {roster.map((h, i) => (

                            <article
                                key={h.id}
                                className={
                                    `panel kn-card ${cardState(h.id)}`
                                }
                            >

                                <div className={'avatar avatar-' + i}>
                                    <img
                                        src={`./art/${h.id}.svg`}
                                        alt=""
                                    />

                                    <small>
                                        AVP / {h.id.toUpperCase()}
                                    </small>
                                </div>

                                <h3>{h.name}</h3>

                                <div className="fields">

                                    {(['cost', 'power'] as const)
                                        .map(k => (

                                        <label key={k}>

                                            {k === 'cost'
                                                ? 'Costo'
                                                : 'Poder'}

                                            <input
                                                type="number"
                                                min={k === 'cost' ? 1 : 0}
                                                max="999"
                                                value={h[k]}
                                                onChange={e => {
                                                    clear();

                                                    const value = Math.max(
                                                        k === 'cost' ? 1 : 0,
                                                        Math.min(
                                                            999,
                                                            Math.floor(
                                                                +e.target.value
                                                            )
                                                        )
                                                    );

                                                    setRoster(old =>
                                                        old.map(x =>
                                                            x.id === h.id
                                                                ? {
                                                                    ...x,
                                                                    [k]: value
                                                                  }
                                                                : x
                                                        )
                                                    );
                                                }}
                                            />

                                        </label>
                                    ))}

                                </div>

                                <div className="kn-ratio">
                                    Poder / costo
                                    <b>
                                        {(h.power / h.cost).toFixed(2)}
                                    </b>
                                </div>


                            <div className="kn-mark">

                                {results.map(result => {

                                    const state = heroState(result, h.id);

                                    if (!state) return null;

                                    return (
                                        <span
                                            key={result.method}
                                            className={`trace-${state.type}`}
                                        >
                                            {result.method === 'exact'
                                                ? 'EXACTO'
                                                : 'GREEDY'}

                                            {' / '}

                                            {state.label}
                                        </span>
                                    );
                                })}

                            </div>

                            </article>

                        ))}

                    </div>

                    {/* PLAYBACK CONTROLS */}
                    <div className="panel kn-controls">

                        <button
                            disabled={loading}
                            onClick={run}
                        >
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

                        <small>
                            PASO {step} / {max}
                        </small>

                    </div>

                    {error && (
                        <p role="alert" style={{ color: '#ef4444' }}>
                            {error}
                        </p>
                    )}


                    {results.length > 0 && (
                        <div className="panel kn-trace">

                            <small>REGISTRO DE EJECUCIÓN</small>

                            <div className="kn-trace-grid">

                                {results.map(result => {

                                    const visible = result.steps.slice(0, step);

                                    return (
                                        <div
                                            className="kn-trace-column"
                                            key={result.method}
                                        >
                                            <h4>
                                                {result.method === 'exact'
                                                    ? 'FUERZA BRUTA'
                                                    : 'MODIFIED GREEDY'}
                                            </h4>

                                            {!visible.length && (
                                                <p>Esperando inicio...</p>
                                            )}

                                            <div className="kn-trace-log">

                                                {visible
                                                    .slice(-6)
                                                    .reverse()
                                                    .map((event, index) => (

                                                        <div
                                                            key={visible.length - index}
                                                            className={
                                                                `kn-trace-entry trace-${
                                                                    event.type ?? 'evaluate'
                                                                }`
                                                            }
                                                        >
                                                            <small>
                                                                #{
                                                                    String(
                                                                        visible.length - index
                                                                    ).padStart(2, '0')
                                                                }

                                                                {' / '}

                                                                {eventLabel(event)}
                                                            </small>

                                                            <p>{event.message}</p>
                                                        </div>

                                                    ))}

                                            </div>
                                        </div>
                                    );
                                })}

                            </div>
                        </div>
                    )}

                </section>

                {/* RESULTS */}
                <section className="panel kn-results">

                    <small>RESULTADOS / MOTOR C++</small>

                    {loading && (
                        <p>Ejecutando algoritmos...</p>
                    )}

                    {!loading && !results.length && (
                        <p>Esperando ejecución.</p>
                    )}

 
                    {results.map(r => {

                        const event = currentEvent(r);

                        const best = bestEvent(r);

                        const selected = roster.filter(h =>
                            active(r).includes(h.id)
                        );

                        const cost = event?.totalCost ?? selected.reduce(
                            (n, h) => n + h.cost, 0
                        );

                        const power = event?.totalPower ?? selected.reduce(
                            (n, h) => n + h.power, 0
                        );

                        const exceeded = cost > budget;

                        const finished = event?.type === 'finish';

                        return (
                            <div
                                className="kn-result"
                                key={r.method}
                            >

                                <small>
                                    {r.method === 'exact'
                                        ? 'FUERZA BRUTA'
                                        : 'MODIFIED GREEDY'}
                                </small>

                                <div
                                    className={
                                        `kn-event-status trace-${
                                            event?.type ?? 'start'
                                        }`
                                    }
                                >
                                    {eventLabel(event)}
                                </div>

                                <p className="kn-result-label">
                                    {finished
                                        ? 'SOLUCIÓN FINAL'
                                        : r.method === 'exact'
                                            ? 'COMBINACIÓN ACTUAL'
                                            : 'PODER ACUMULADO'}
                                </p>

                                <h2 className={exceeded ? 'kn-over' : ''}>
                                    {power} <span>PTS</span>
                                </h2>

                                <progress
                                    className={exceeded ? 'kn-over-progress' : ''}
                                    max={budget || 1}
                                    value={Math.min(cost, budget)}
                                />

                                <p className={exceeded ? 'kn-over' : ''}>
                                    {cost} / {budget} créditos
                                    · {selected.length} héroes
                                </p>

                                {exceeded && (
                                    <p className="kn-over">
                                        Presupuesto excedido por
                                        {' '}{cost - budget} créditos
                                    </p>
                                )}

                                <p>
                                    {selected
                                        .map(h => h.name)
                                        .join(', ') || 'Sin selección'}
                                </p>

                                {r.method === 'exact' && (
                                    <div className="kn-best">

                                        <small>
                                            MEJOR SOLUCIÓN ENCONTRADA
                                        </small>

                                        <h3>
                                            {best?.totalPower ?? 0} PTS
                                        </h3>

                                        <p>
                                            {best?.totalCost ?? 0}
                                            {' / '}
                                            {budget} créditos
                                        </p>

                                        <p>
                                            {roster
                                                .filter(h =>
                                                    best?.ids.includes(h.id)
                                                )
                                                .map(h => h.name)
                                                .join(', ') || 'Sin selección'}
                                        </p>

                                    </div>
                                )}

                                <div className="kn-metrics">

                                    <div>
                                        <small>
                                            {r.method === 'exact'
                                                ? 'LLAMADAS RECURSIVAS'
                                                : 'OPERACIONES'}
                                        </small>

                                        <strong>
                                            {(event?.operations ?? 0)
                                                .toLocaleString()}
                                        </strong>
                                    </div>

                                    <div>
                                        <small>TIEMPO C++</small>

                                        <strong>
                                            {r.executionTimeMs !== null
                                                ? `${r.executionTimeMs.toFixed(6)} ms`
                                                : 'NO MEDIDO'}
                                        </strong>
                                    </div>

                                    <div>
                                        <small>EVENTOS</small>

                                        <strong>
                                            {Math.min(step, r.steps.length)}
                                            {' / '}
                                            {r.steps.length}
                                        </strong>
                                    </div>

                                </div>

                                <div
                                    className={
                                        `kn-current-event trace-${
                                            event?.type ?? 'start'
                                        }`
                                    }
                                    aria-live="polite"
                                >
                                    {event?.message || 'Esperando inicio'}
                                </div>

                            </div>
                        );
                    })}


                    {exactResult &&
                     approximateResult &&
                     step >= max && (

                        <div className="kn-result">

                            <small>CALIDAD DE APROXIMACIÓN</small>

                            <h2>
                                {quality.toFixed(2)}
                                <span>%</span>
                            </h2>

                            <progress
                                max={100}
                                value={quality}
                            />

                            <p>
                                Brecha: {
                                    (100 - quality).toFixed(2)
                                }%
                            </p>

                        </div>
                    )}

                </section>

            </div>

        </div>
    );
}
