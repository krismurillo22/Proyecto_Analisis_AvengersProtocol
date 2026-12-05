export type Method = 'exact' | 'approximate';
export type Hero = {id:string; name:string; cost:number; power:number; skills:string[]};
export type City = {id:string; name:string; x:number; y:number};
export type Inputs = {knapsack:{heroes:Hero[]; budget:number}; tsp:{cities:City[]; startId:string}; 'set-cover':{heroes:Hero[]; required:string[]}};
export type Problem = keyof Inputs;
// Draft contract: agree on event payloads before implementing C++ adapters.
export type Result<P extends Problem> = {problem:P; method:Method; status:'success'|'infeasible'|'limit'|'error'; executionTimeMs:number|null; objectiveValue:number|null; solutionIds:string[]; steps:{message:string; ids:string[]}[]};
