import { useEffect, useRef, useState } from 'react';
import type { MouseEvent } from 'react';
import { ChevronLeft, ChevronRight, ChevronsRight, Pause, Play, RotateCcw, X } from 'lucide-react';
import type { City, ExecutionStep, Inputs, Result } from '../contracts';
import { cities } from './data';
import './tsp.css';

const maxCities = 10;
const methodNames = { exact: 'Recursivo', iterative: 'Iterativo' };
type TspMethod = keyof typeof methodNames;
type TspResult = Result<'tsp'> & {
    method: TspMethod;
    objectiveValue: number;
    executionTimeMs: number;
};

async function solve(input: Inputs['tsp'], method: TspMethod, signal: AbortSignal): Promise<TspResult> {
    const response = await fetch('http://127.0.0.1:3001/api/solve', {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify({ problem: 'tsp', method, input }),
        signal
    });

    if (!response.ok) {
        throw new Error('El servidor devolvió un error (' + response.status + ').');
    }

    const result: Result<'tsp'> = await response.json();
    if (result.status === 'limit') {
        throw new Error('El límite es de ' + maxCities + ' ciudades.');
    }
    if (result.status !== 'success' || result.method !== method || !result.steps.length ||
        result.objectiveValue === null || result.executionTimeMs === null) {
        throw new Error('El motor no pudo calcular la ruta.');
    }
    return {
        ...result,
        method,
        objectiveValue: result.objectiveValue,
        executionTimeMs: result.executionTimeMs
    };
}

function mapPosition(event: MouseEvent<SVGSVGElement>) {
    const matrix = event.currentTarget.getScreenCTM();
    if (!matrix) return;

    const point = new DOMPoint(event.clientX, event.clientY).matrixTransform(matrix.inverse());
    if (point.x >= 15 && point.x <= 785 && point.y >= 15 && point.y <= 385) {
        return point;
    }
}

function distanceLabel(step: ExecutionStep) {
    if (step.type === 'start') return 'Base de salida';
    if (step.type === 'visit') return 'Distancia recorrida';
    if (step.type === 'finish') return 'Distancia mínima';
    return 'Distancia de la ruta';
}

export function Tsp() {
    const [points, setPoints] = useState<City[]>(cities);
    const [base, setBase] = useState(cities[0].id);
    const [method, setMethod] = useState<TspMethod | 'compare'>('compare');
    const [results, setResults] = useState<TspResult[]>([]);
    const [step, setStep] = useState(0);
    const [playing, setPlaying] = useState(false);
    const [speed, setSpeed] = useState(1);
    const [loading, setLoading] = useState(false);
    const [error, setError] = useState('');
    const pending = useRef<AbortController | null>(null);

    const last = Math.max(0, ...results.map(result => result.steps.length - 1));
    const complete = results.length > 0 && step === last;
    const byId = new Map(points.map(city => [city.id, city]));
    const frames = results.map(result => {
        const event = result.steps[Math.min(step, result.steps.length - 1)];
        const route = event.ids.map(id => byId.get(id)!);
        return { result, event, route };
    });

    useEffect(() => () => pending.current?.abort(), []);

    useEffect(() => {
        if (!playing) return;
        const timer = window.setTimeout(() => {
            setStep(step + 1);
            if (step + 1 >= last) setPlaying(false);
        }, 750 / speed);
        return () => window.clearTimeout(timer);
    }, [playing, step, last, speed]);

    function seek(index: number) {
        setPlaying(false);
        setStep(index);
    }

    function clear() {
        pending.current?.abort();
        pending.current = null;
        seek(0);
        setResults([]);
        setLoading(false);
        setError('');
    }

    function addCity(event: MouseEvent<SVGSVGElement>) {
        if (points.length >= maxCities) return;
        const point = mapPosition(event);
        if (!point) return;

        let number = 1;
        while (points.some(city => city.name === 'Destino ' + number)) number++;
        clear();
        setPoints([...points, {
            id: crypto.randomUUID(),
            name: 'Destino ' + number,
            x: point.x,
            y: point.y
        }]);
    }

    async function run() {
        clear();
        const controller = new AbortController();
        pending.current = controller;
        setLoading(true);

        const input = { cities: points, startId: base };
        const methods: TspMethod[] = method === 'compare' ? ['exact', 'iterative'] : [method];
        try {
            // Use one snapshot and measure each method separately.
            const responses: TspResult[] = [];
            for (const selected of methods) {
                responses.push(await solve(input, selected, controller.signal));
            }
            if (controller.signal.aborted) return;
            setResults(responses);
            setPlaying(true);
        } catch (err) {
            if (controller.signal.aborted) return;
            if (err instanceof TypeError) {
                setError('No se pudo conectar con el motor. Verifica que el servidor esté activo.');
            } else {
                setError(err instanceof Error ? err.message : 'No se pudo calcular la ruta.');
            }
        } finally {
            if (pending.current === controller) {
                pending.current = null;
                setLoading(false);
            }
        }
    }

    return (
        <div className="tsp">
            <small>OPERACIÓN 02 / TSP MÉTRICO</small>
            <h1 className="module-title">Global Rescue Protocol</h1>
            <p>Visita cada ciudad una vez y regresa a la base con la menor distancia posible.</p>

            <div className="tsp-layout">
                <section className="panel tsp-config">
                    <small>PLAN DE VUELO</small>
                    <h2>{points.length} {points.length === 1 ? 'ciudad' : 'ciudades'}</h2>
                    <label>
                        Base
                        <select value={base} onChange={e => {
                            clear();
                            setBase(e.target.value);
                        }}>
                            {points.map(city => (
                                <option key={city.id} value={city.id}>{city.name}</option>
                            ))}
                        </select>
                    </label>
                    <label>
                        Método
                        <select value={method} onChange={e => {
                            clear();
                            setMethod(e.target.value as typeof method);
                        }}>
                            <option value="compare">Comparación</option>
                            <option value="exact">Recursivo</option>
                            <option value="iterative">Iterativo</option>
                        </select>
                    </label>
                    <p>
                        {points.length === maxCities
                            ? 'Límite de 10 ciudades. Elimina un destino para agregar otro.'
                            : 'Haz clic en el mapa para agregar destinos. Máximo 10 ciudades.'}
                    </p>
                    <div className="tsp-list">
                        {points.map(city => (
                            <div key={city.id} className={city.id === base ? 'tsp-base' : ''}>
                                {city.name}
                                <button aria-label={'Eliminar ' + city.name}
                                    disabled={city.id === base}
                                    onClick={() => {
                                        clear();
                                        setPoints(points.filter(p => p.id !== city.id));
                                    }}>
                                    <X size={13}/>
                                </button>
                            </div>
                        ))}
                    </div>
                    <button className="tsp-restore" onClick={() => {
                        clear();
                        setPoints(cities);
                        setBase(cities[0].id);
                    }}>
                        <RotateCcw size={13}/> Restaurar mapa
                    </button>
                </section>

                <section className="panel tsp-board">
                    <div className="tsp-heading">
                        <small>RED GLOBAL / MAPA TÁCTICO</small>
                        <div className="tsp-legend">
                            {method !== 'iterative' && <span className="tsp-exact">Recursivo</span>}
                            {method !== 'exact' && <span className="tsp-iterative">Iterativo</span>}
                        </div>
                    </div>
                    <svg className="tsp-map" viewBox="0 0 800 400"
                        aria-label="Mapa táctico de ciudades" onClick={addCity}>
                        <defs>
                            <pattern id="tspgrid" width="25" height="25" patternUnits="userSpaceOnUse">
                                <path d="M25 0H0V25" fill="none" stroke="#203b50"/>
                            </pattern>
                        </defs>
                        <rect width="800" height="400" fill="url(#tspgrid)"/>
                        <g fill="#123044" stroke="#28546a" strokeWidth="1">
                            <path d="M48 60L110 35 190 45 250 90 208 132 185 180 135 155 95 105Z"/>
                            <path d="M200 210L260 205 290 255 260 335 230 365 205 300Z"/>
                            <path d="M305 65L370 45 410 85 470 55 580 45 715 85 735 140 650 165 590 145 545 215 495 175 435 140 380 125 330 110Z"/>
                            <path d="M350 145L420 135 460 200 410 285 375 245Z"/>
                            <path d="M600 285L680 265 730 310 690 350 610 340Z"/>
                        </g>
                        {frames.map(({ result, route }) => (
                            <polyline key={result.method} className={'tsp-' + result.method}
                                points={route.map(city => city.x + ',' + city.y).join(' ')}
                                fill="none" stroke="currentColor" strokeWidth="3"
                                strokeDasharray={result.method === 'iterative' ? '9 6' : undefined}
                                strokeLinejoin="round" pointerEvents="none"/>
                        ))}
                        {points.map(city => (
                            <g key={city.id} onClick={event => event.stopPropagation()}>
                                <circle cx={city.x} cy={city.y} r="10" fill="#081421"
                                    stroke={city.id === base ? '#00c8ff' : '#f59e0b'} strokeWidth="2"/>
                                <circle cx={city.x} cy={city.y} r="3.5" fill="#edf5ff"/>
                                <text x={city.x + (city.x > 665 ? -15 : 15)}
                                    textAnchor={city.x > 665 ? 'end' : 'start'}
                                    y={city.y + (city.y < 32 ? 22 : -12)}>
                                    {city.name}
                                </text>
                            </g>
                        ))}
                        {frames.map(({ result, event, route }) => {
                            if (event.type !== 'visit' && event.type !== 'finish') return null;
                            const city = route[route.length - 1];
                            return (
                                <g key={result.method} className={'tsp-' + result.method}
                                    transform={'translate(' + city.x + ' ' + city.y + ')'}
                                    pointerEvents="none">
                                    <path d="M0 -16L5 -5 17 7 17 11 5 7 3 15 -3 15 -5 7 -17 11 -17 7 -5 -5Z"
                                        fill="currentColor" stroke="#081421" strokeWidth="1.5"/>
                                </g>
                            );
                        })}
                    </svg>
                    <div className="tsp-controls">
                        <button disabled={loading} onClick={run}>
                            <Play size={14} fill="currentColor"/>
                            {loading ? 'Calculando…' : 'Ejecutar'}
                        </button>
                        <button disabled={!results.length || complete} onClick={() => setPlaying(!playing)}>
                            {playing ? <Pause size={14}/> : <Play size={14}/>}
                            {playing ? 'Pausar' : 'Continuar'}
                        </button>
                        <button aria-label="Anterior" title="Anterior" disabled={step === 0}
                            onClick={() => seek(step - 1)}><ChevronLeft size={15}/></button>
                        <button aria-label="Siguiente" title="Siguiente" disabled={step >= last}
                            onClick={() => seek(step + 1)}><ChevronRight size={15}/></button>
                        <button aria-label="Reiniciar" title="Reiniciar" disabled={!results.length}
                            onClick={() => seek(0)}><RotateCcw size={14}/></button>
                        <button disabled={step >= last} onClick={() => seek(last)}>
                            Ir al resultado <ChevronsRight size={15}/>
                        </button>
                        <select aria-label="Velocidad" value={speed} onChange={e => setSpeed(+e.target.value)}>
                            {[0.5, 1, 2, 4, 8].map(value => (
                                <option key={value} value={value}>{value}×</option>
                            ))}
                        </select>
                    </div>
                    {error && <p role="alert">{error}</p>}
                    {results.length > 0 && (
                        <>
                            <div className="tsp-progress">
                                <input aria-label="Paso de la reproducción" type="range" min={0}
                                    max={last} value={step} onChange={e => seek(+e.target.value)}/>
                                <span>Paso {step + 1} / {last + 1}</span>
                            </div>
                            {frames.map(({ result, event, route }) => (
                                <div className="tsp-trace" key={result.method}>
                                    <strong className={'tsp-' + result.method}>
                                        {methodNames[result.method]}
                                    </strong>
                                    <span>{event.message}</span>
                                    <p>{route.map(city => city.name).join(' → ')}</p>
                                </div>
                            ))}
                        </>
                    )}
                </section>

                <section className="panel tsp-results">
                    <small>RESULTADOS / C++</small>
                    {!results.length && (
                        <p>{loading ? 'Evaluando rutas…' : 'Esperando ejecución.'}</p>
                    )}
                    {frames.map(({ result, event }) => (
                        <div className="tsp-result" key={result.method}>
                            <h3 className={'tsp-' + result.method}>{methodNames[result.method]}</h3>
                            <span>{distanceLabel(event)}</span>
                            <h2>{event.totalDistance?.toFixed(2)} u</h2>
                            <span>Rutas evaluadas</span>
                            <strong>{event.operations?.toLocaleString('es-HN')}</strong>
                            <span>Tiempo C++</span>
                            <strong>{result.executionTimeMs.toFixed(6)} ms</strong>
                        </div>
                    ))}
                    {complete && results.length === 2 && (
                        <div className="tsp-difference">
                            <span>Diferencia de distancia</span>
                            <strong>{Math.abs(results[0].objectiveValue - results[1].objectiveValue).toFixed(2)} u</strong>
                        </div>
                    )}
                    <p>Distancias en unidades euclidianas del mapa.</p>
                </section>
            </div>
        </div>
    );
}
