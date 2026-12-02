// ============================================================================
// six.ts - SixM Standard Library (TypeScript/JavaScript)
// Mirrors six.lua / citizen.lua for JS/TS runtime
// ============================================================================

// ============================================================================
// Promise Extensions (ES6+)
// ============================================================================

interface PromiseConstructor {
    // Already standard
}

// Add finally if not present (older environments)
if (!Promise.prototype.finally) {
    Promise.prototype.finally = function(onFinally?: () => void): Promise<any> {
        return this.then(
            (value) => Promise.resolve(onFinally?.()).then(() => value),
            (reason) => Promise.resolve(onFinally?.()).then(() => { throw reason; })
        );
    };
}

// ============================================================================
// Event System
// ============================================================================

interface EventHandler {
    (args: any[]): void;
}

interface EventHandlers {
    [eventName: string]: EventHandler[];
}

const eventHandlers: EventHandlers = {};
const serverEventHandlers: EventHandlers = {};

export function AddEventHandler(eventName: string, handler: EventHandler): number {
    const resource = GetCurrentResourceName();
    const id = (eventHandlers[eventName]?.length || 0) + 1;
    if (!eventHandlers[eventName]) eventHandlers[eventName] = [];
    eventHandlers[eventName].push({ id, handler, resource } as any);
    return id;
}

export function RemoveEventHandler(id: number): boolean {
    for (const eventName in eventHandlers) {
        const handlers = eventHandlers[eventName];
        const index = handlers.findIndex((h: any) => h.id === id);
        if (index !== -1) {
            handlers.splice(index, 1);
            return true;
        }
    }
    return false;
}

export function TriggerEvent(eventName: string, ...args: any[]): void {
    const handlers = eventHandlers[eventName];
    if (!handlers) return;

    for (const h of handlers) {
        try {
            h.handler(args);
        } catch (err) {
            Citizen.Trace(`Error in event handler for ${eventName}: ${err}\n`);
        }
    }
}

export function TriggerServerEvent(eventName: string, ...args: any[]): void {
    TriggerServerEventInternal(eventName, ...args);
}

export function RegisterNetEvent(eventName: string): void {
    serverEventHandlers[eventName] = true;
}

// ============================================================================
// Export System
// ============================================================================

interface ExportEntry {
    handler: Function;
    resource: string;
}

const exports: { [resource: string]: { [name: string]: ExportEntry } } = {};
const serverExports: { [resource: string]: { [name: string]: ExportEntry } } = {};

function createExportProxy(resourceName: string, isServer: boolean): any {
    const expTable = isServer ? serverExports : exports;
    const resourceExports = expTable[resourceName] || {};

    return new Proxy({}, {
        get(target: any, prop: string | symbol) {
            if (typeof prop === 'symbol') return undefined;
            const entry = resourceExports[prop];
            if (entry) {
                return (...args: any[]) => {
                    if (isServer) {
                        return TriggerServerExport(resourceName, prop, ...args);
                    } else {
                        return TriggerClientExport(resourceName, prop, ...args);
                    }
                };
            }
            return undefined;
        },
        apply(target: any, thisArg: any, args: any[]) {
            if (args.length === 0) return undefined;
            const funcName = args[0];
            const funcArgs = args.slice(1);
            const entry = resourceExports[funcName];
            if (entry) {
                if (isServer) {
                    return TriggerServerExport(resourceName, funcName, ...funcArgs);
                } else {
                    return TriggerClientExport(resourceName, funcName, ...funcArgs);
                }
            }
            return undefined;
        },
        ownKeys() {
            return Object.keys(resourceExports);
        },
        getOwnPropertyDescriptor(target: any, prop: string) {
            if (resourceExports[prop]) {
                return { enumerable: true, configurable: true };
            }
            return undefined;
        }
    });
}

// Global exports object
const globalExports = new Proxy({}, {
    get(target: any, prop: string | symbol) {
        if (typeof prop === 'symbol') return undefined;
        return createExportProxy(prop, false);
    }
});

const globalServerExports = new Proxy({}, {
    get(target: any, prop: string | symbol) {
        if (typeof prop === 'symbol') return undefined;
        return createExportProxy(prop, true);
    }
});

// Make available globally
declare global {
    const exports: any;
    const server_exports: any;
}

(globalThis as any).exports = globalExports;
(globalThis as any).server_exports = globalServerExports;

// ============================================================================
// Utility Functions
// ============================================================================

// Table/Object utilities
export const table = {
    copy<T>(t: T, deep = false): T {
        if (!deep) return { ...t };
        return JSON.parse(JSON.stringify(t));
    },

    merge<T extends object>(t1: T, t2: Partial<T>, deep = false): T {
        const result = { ...t1 };
        for (const key in t2) {
            if (deep && typeof t2[key] === 'object' && typeof result[key] === 'object') {
                result[key] = table.merge(result[key] as object, t2[key] as object, true);
            } else {
                (result as any)[key] = t2[key];
            }
        }
        return result;
    },

    find<T>(t: T[], predicate: (v: any, k: any) => boolean): [any, any] | null {
        for (const k in t) {
            if (predicate(t[k], k)) return [k, t[k]];
        }
        return null;
    },

    filter<T>(t: T[], predicate: (v: any, k: any) => boolean): T[] {
        return t.filter((v, k) => predicate(v, k));
    },

    map<T, U>(t: T[], fn: (v: any, k: any) => U): U[] {
        return t.map((v, k) => fn(v, k));
    },

    keys(t: any): string[] {
        return Object.keys(t);
    },

    values(t: any): any[] {
        return Object.values(t);
    },

    empty(t: any): boolean {
        return Object.keys(t).length === 0;
    },

    count(t: any): number {
        return Object.keys(t).length;
    }
};

// String utilities
export const string = {
    split(str: string, sep = '\\s'): string[] {
        return str.split(new RegExp(sep));
    },

    trim(str: string): string {
        return str.trim();
    },

    startsWith(str: string, prefix: string): boolean {
        return str.startsWith(prefix);
    },

    endsWith(str: string, suffix: string): boolean {
        return str.endsWith(suffix);
    }
};

// Math utilities
export const math = {
    clamp(v: number, min: number, max: number): number {
        return Math.max(min, Math.min(max, v));
    },

    lerp(a: number, b: number, t: number): number {
        return a + (b - a) * t;
    },

    round(v: number, precision = 0): number {
        const mult = 10 ** precision;
        return Math.round(v * mult) / mult;
    },

    sign(v: number): number {
        return v > 0 ? 1 : v < 0 ? -1 : 0;
    }
};

// ============================================================================
// Vector Classes
// ============================================================================

export class Vector3 {
    x: number;
    y: number;
    z: number;

    constructor(x = 0, y = 0, z = 0) {
        this.x = x;
        this.y = y;
        this.z = z;
    }

    static fromArray(arr: number[]): Vector3 {
        return new Vector3(arr[0], arr[1], arr[2]);
    }

    add(other: Vector3): Vector3 {
        return new Vector3(this.x + other.x, this.y + other.y, this.z + other.z);
    }

    sub(other: Vector3): Vector3 {
        return new Vector3(this.x - other.x, this.y - other.y, this.z - other.z);
    }

    mul(scalar: number): Vector3 {
        return new Vector3(this.x * scalar, this.y * scalar, this.z * scalar);
    }

    div(scalar: number): Vector3 {
        return new Vector3(this.x / scalar, this.y / scalar, this.z / scalar);
    }

    length(): number {
        return Math.sqrt(this.x ** 2 + this.y ** 2 + this.z ** 2);
    }

    lengthSquared(): number {
        return this.x ** 2 + this.y ** 2 + this.z ** 2;
    }

    normalized(): Vector3 {
        const len = this.length();
        return len > 0 ? this.div(len) : new Vector3(0, 0, 0);
    }

    dot(other: Vector3): number {
        return this.x * other.x + this.y * other.y + this.z * other.z;
    }

    cross(other: Vector3): Vector3 {
        return new Vector3(
            this.y * other.z - this.z * other.y,
            this.z * other.x - this.x * other.z,
            this.x * other.y - this.y * other.x
        );
    }

    distance(other: Vector3): number {
        return this.sub(other).length();
    }

    toArray(): number[] {
        return [this.x, this.y, this.z];
    }

    toString(): string {
        return `vector3(${this.x.toFixed(2)}, ${this.y.toFixed(2)}, ${this.z.toFixed(2)})`;
    }

    // Operator overloads via methods
    static add(a: Vector3, b: Vector3): Vector3 { return a.add(b); }
    static sub(a: Vector3, b: Vector3): Vector3 { return a.sub(b); }
    static mul(a: Vector3, s: number): Vector3 { return a.mul(s); }
    static div(a: Vector3, s: number): Vector3 { return a.div(s); }
}

export class Vector4 {
    x: number;
    y: number;
    z: number;
    w: number;

    constructor(x = 0, y = 0, z = 0, w = 1) {
        this.x = x;
        this.y = y;
        this.z = z;
        this.w = w;
    }

    add(other: Vector4): Vector4 {
        return new Vector4(this.x + other.x, this.y + other.y, this.z + other.z, this.w + other.w);
    }

    sub(other: Vector4): Vector4 {
        return new Vector4(this.x - other.x, this.y - other.y, this.z - other.z, this.w - other.w);
    }

    mul(scalar: number): Vector4 {
        return new Vector4(this.x * scalar, this.y * scalar, this.z * scalar, this.w * scalar);
    }

    toString(): string {
        return `vector4(${this.x.toFixed(2)}, ${this.y.toFixed(2)}, ${this.z.toFixed(2)}, ${this.w.toFixed(2)})`;
    }
}

// Global constructors
(globalThis as any).vector3 = Vector3;
(globalThis as any).vector4 = Vector4;

// ============================================================================
// Citizen Namespace (Core API)
// ============================================================================

export namespace Citizen {
    export function CreateThread(fn: () => void): number {
        return CreateThreadInternal(fn);
    }

    export function CreateThreadNow(fn: () => void, ...args: any[]): number {
        return CreateThreadNowInternal(fn, ...args);
    }

    export function Wait(ms: number): void {
        WaitInternal(ms);
    }

    export function Await<T>(promise: Promise<T>): T {
        return AwaitInternal(promise);
    }

    export function InvokeFunctionReference(ref: number, ...args: any[]): any {
        return InvokeFunctionReferenceInternal(ref, ...args);
    }

    export function GetGameTimer(): number {
        return GetGameTimerInternal();
    }

    export function Trace(msg: string): void {
        TraceInternal(msg);
    }

    export function Print(...args: any[]): void {
        TraceInternal(args.map(String).join('\t') + '\n');
    }

    export function GetCurrentResourceName(): string {
        return GetCurrentResourceNameInternal();
    }

    export function GetResourceState(name: string): string {
        return GetResourceStateInternal(name);
    }
}

// ============================================================================
// JSON Support
// ============================================================================

export const json = {
    encode(value: any): string {
        return JSON.stringify(value);
    },

    decode(str: string): any {
        return JSON.parse(str);
    }
};

// ============================================================================
// Debug
// ============================================================================

export const debug = {
    traceback(thread?: any, msg?: string, level?: number): string {
        return TracebackInternal(thread, msg, level);
    },

    getinfo(thread: any, func: any, what?: string): any {
        return GetInfoInternal(thread, func, what);
    }
};

// ============================================================================
// Console
// ============================================================================

export const console = {
    log(...args: any[]): void {
        Citizen.Trace(args.map(String).join(' ') + '\n');
    },

    error(...args: any[]): void {
        Citizen.Trace('[ERROR] ' + args.map(String).join(' ') + '\n');
    },

    warn(...args: any[]): void {
        Citizen.Trace('[WARN] ' + args.map(String).join(' ') + '\n');
    },

    info(...args: any[]): void {
        Citizen.Trace('[INFO] ' + args.map(String).join(' ') + '\n');
    },

    debug(...args: any[]): void {
        Citizen.Trace('[DEBUG] ' + args.map(String).join(' ') + '\n');
    }
};

// ============================================================================
// Native Invocation (Game Natives)
// ============================================================================

export function InvokeNative(hash: number | string, ...args: any[]): any {
    return InvokeNativeInternal(hash, ...args);
}

export function GetHashKey(str: string): number {
    return GetHashKeyInternal(str);
}

// ============================================================================
// Timers
// ============================================================================

export function SetTimeout(handler: () => void, ms: number): number {
    return SetTimeoutInternal(handler, ms);
}

export function ClearTimeout(id: number): void {
    ClearTimeoutInternal(id);
}

export function SetInterval(handler: () => void, ms: number): number {
    return SetIntervalInternal(handler, ms);
}

export function ClearInterval(id: number): void {
    ClearIntervalInternal(id);
}

// ============================================================================
// State Bags (OneSync v2)
// ============================================================================

export class StateBag {
    private owner: number;
    private scope: number;

    constructor(owner: number, scope = 0) {
        this.owner = owner;
        this.scope = scope;
    }

    set<T>(key: string, value: T, scope?: number): void {
        StateBagSetInternal(this.owner, key, value, scope ?? this.scope);
    }

    get<T>(key: string): T | undefined {
        return StateBagGetInternal(this.owner, key);
    }

    delete(key: string): void {
        StateBagDeleteInternal(this.owner, key);
    }

    has(key: string): boolean {
        return StateBagHasInternal(this.owner, key);
    }

    keys(): string[] {
        return StateBagKeysInternal(this.owner);
    }
}

export const GlobalState = new StateBag(0, 0); // Global state bag

// ============================================================================
// Entity Sync
// ============================================================================

export interface EntitySnapshot {
    handle: number;
    type: number;
    model: number;
    position: Vector3;
    rotation: Vector3;
    velocity: Vector3;
    flags: number;
    stateBag: number;
    timestamp: number;
}

export function GetEntityCoords(entity: number): Vector3 {
    return GetEntityCoordsInternal(entity);
}

export function SetEntityCoords(entity: number, x: number, y: number, z: number): void {
    SetEntityCoordsInternal(entity, x, y, z);
}

export function GetEntityModel(entity: number): number {
    return GetEntityModelInternal(entity);
}

// ============================================================================
// Player
// ============================================================================

export function GetPlayerPed(player: number): number {
    return GetPlayerPedInternal(player);
}

export function GetPlayerName(player: number): string {
    return GetPlayerNameInternal(player);
}

export function GetPlayerServerId(player: number): number {
    return GetPlayerServerIdInternal(player);
}

export function GetPlayerFromServerId(serverId: number): number {
    return GetPlayerFromServerIdInternal(serverId);
}

// ============================================================================
// Chat
// ============================================================================

export function SendChatMessage(message: string): void {
    SendChatMessageInternal(message);
}

// ============================================================================
// Math/Distance
// ============================================================================

export function Vdist(x1: number, y1: number, z1: number, x2: number, y2: number, z2: number): number {
    return Math.sqrt((x1-x2)**2 + (y1-y2)**2 + (z1-z2)**2);
}

export function Vdist2(x1: number, y1: number, z1: number, x2: number, y2: number, z2: number): number {
    return (x1-x2)**2 + (y1-y2)**2 + (z1-z2)**2;
}

// ============================================================================
// Export for require()
// ============================================================================

export default {
    Vector3,
    Vector4,
    Citizen,
    json,
    debug,
    console,
    table,
    string,
    math,
    StateBag,
    GlobalState,
    InvokeNative,
    GetHashKey,
    SetTimeout,
    ClearTimeout,
    SetInterval,
    ClearInterval,
    Vdist,
    Vdist2,
    GetEntityCoords,
    SetEntityCoords,
    GetEntityModel,
    GetPlayerPed,
    GetPlayerName,
    GetPlayerServerId,
    GetPlayerFromServerId,
    SendChatMessage,
    AddEventHandler,
    RemoveEventHandler,
    TriggerEvent,
    TriggerServerEvent,
    RegisterNetEvent
};