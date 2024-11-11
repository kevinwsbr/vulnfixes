import type {Key} from "@aedart/contracts/support";
import type {
    Context,
    MetaCallback,
    MetaEntry,
    MetadataRecord,
    MetaTargetContext
} from "@aedart/contracts/support/meta";
import { METADATA } from "@aedart/contracts/support/meta";
import { set, get } from "@aedart/support/objects";
import { cloneDeep } from "lodash-es";

const registry: WeakMap<object, MetadataRecord> = new WeakMap<object, MetadataRecord>();

export function meta(
    key: Key | MetaCallback,
    value?: unknown
) {
    return (target: object, context: Context) => {
        switch(context.kind) {
            case 'class':
                return save(
                    resolveMetaTargetContext(target, target, context),
                    context,
                    key,
                    value
                );
            case 'field':
                return function(this: unknown, initialValue: unknown) {
                    save(
                        resolveMetaTargetContext(target, this, context),
                        context,
                        key,
                        value
                    );
                    return initialValue;
                }
            default:
                context.addInitializer(function(this: unknown) {
                    save(
                        resolveMetaTargetContext(target, this, context),
                        context,
                        key,
                        value
                    );
                });
                return;
        }
    }
}

export function getMeta<T, D = unknown>(owner: object, key: Key, defaultValue?: D): T | D | undefined
{
    const metadata: Readonly<MetadataRecord> | undefined = getAllMeta(owner);
    if (metadata === undefined) {
        return defaultValue;
    }
    
    return get(metadata, key, defaultValue);
}

export function getAllMeta(owner: object): Readonly<MetadataRecord> | undefined
{
    return Reflect.get(owner, METADATA) ?? undefined;
}

function save(
    targetContext: MetaTargetContext,
    context: Context,
    key: Key | MetaCallback,
    value?: unknown,
)
{
    const useMetaFromContext: boolean = Reflect.has(context, 'metadata') && typeof context.metadata === 'object';
    const metadata: MetadataRecord = resolveMetadataRecord(targetContext.owner, context, useMetaFromContext);

    context.metadata = metadata;

    const initCallbacks: ((this: unknown) => void)[] = [];
    if (typeof key === 'function' && (context.kind !== 'class' && context.kind !== 'field')) {
        context.addInitializer = (callback: (this: unknown) => void) => {
            initCallbacks.push(callback);
        }
    }

    const entry: MetaEntry = resolveEntry(
        targetContext,
        context,
        key,
        value,
    );

    set(metadata, entry.key, entry.value);
    
    if (useMetaFromContext) {
        runIniCallbacks(targetContext, initCallbacks);
        return;
    }

    registry.set(targetContext.owner, metadata);

    Reflect.defineProperty(targetContext.owner, METADATA, {
        get: () => {
            return cloneDeep(registry.get(targetContext.owner));
        },
        configurable: false
    });

    runIniCallbacks(targetContext, initCallbacks);
}

function resolveMetadataRecord(owner: object, context: Context, useMetaFromContext: boolean): MetadataRecord
{
    if (useMetaFromContext) {
        return context.metadata as MetadataRecord;
    }

    let metadata: MetadataRecord = registry.get(owner) ?? {};

    if (Reflect.has(owner, METADATA)) {
        metadata = Object.assign(metadata, Reflect.get(owner, METADATA));
    }

    return metadata;
}

function resolveEntry(
    targetContext: MetaTargetContext,
    context: Context,
    key: Key | MetaCallback,
    value: unknown,
): MetaEntry
{
    if (typeof key === 'function') {
        return (key as MetaCallback)(targetContext.target, context, targetContext.owner);
    }

    return {
        key: (key as Key),
        value: value
    }
}

function runIniCallbacks(targetContext: MetaTargetContext, callbacks: ((this: unknown) => void)[]): void
{
    callbacks.forEach((callback: (this: unknown) => void) => {
        callback.call(targetContext.thisArg);
    });
}

function resolveMetaTargetContext(
    target: object,
    thisArg: unknown,
    context: Context
): MetaTargetContext
{
    return {
        owner: resolveTargetOwner(thisArg, context),
        thisArg: thisArg,
        target: target
    }
}

function resolveTargetOwner(thisArg: unknown, context: Context): object
{
    if (context.kind === 'class') {
        return thisArg as object;
    }

    return (context.static)
        ? thisArg as object
        : Reflect.getPrototypeOf(thisArg as object).constructor;
}
