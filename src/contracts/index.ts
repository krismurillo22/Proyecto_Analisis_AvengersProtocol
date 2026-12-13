
// Knapsack and TSP: exact / iterative.
// Set Cover: exact / approximate / own (own algorithm).
export type Method = 'exact' | 'approximate' | 'iterative' | 'own';

export type Hero = {
    id: string;
    name: string;
    cost: number;
    power: number;
    skills: string[];
};

export type City = {
    id: string;
    name: string;
    x: number;
    y: number;
};

export type Inputs = {
    knapsack: {
        heroes: Hero[];
        budget: number;
    };

    tsp: {
        cities: City[];
        startId: string;
    };

    'set-cover': {
        heroes: Hero[];
        required: string[];
    };
};

export type Problem = keyof Inputs;

export type EventType =
    | 'start'
    | 'evaluate'
    | 'visit'
    | 'reject'
    | 'new_best'
    | 'sort'
    | 'accept'
    | 'compare'
    | 'finish';

export type ExecutionStep = {
    message: string;
    ids: string[];

    type?: EventType;
    totalCost?: number;
    totalPower?: number;
    totalDistance?: number;
    coveredSkills?: string[];
    operations?: number;
    candidateId?: string | null;
};

export type Result<P extends Problem> = {
    problem: P;
    method: Method;

    status:
        | 'success'
        | 'infeasible'
        | 'limit'
        | 'error';

    executionTimeMs: number | null;
    objectiveValue: number | null;

    solutionIds: string[];
    steps: ExecutionStep[];
};
