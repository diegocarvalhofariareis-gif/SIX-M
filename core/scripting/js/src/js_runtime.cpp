#include <sixm/scripting/js/js_runtime.hpp>
#include <sixm/scripting/js/js_context.hpp>
#include <quickjs/quickjs.h>
#include <mutex>

namespace sixm::scripting::js {

// -----------------------------------------------------------------------------
// JSRuntime Implementation
// -----------------------------------------------------------------------------
JSRuntime::JSRuntime(const Config& config) : config_(config) {
    JSRuntime* rt = JS_NewRuntime();
    if (!rt) throw std::runtime_error("Failed to create QuickJS runtime");

    // Set memory limit
    if (config_.max_memory_mb > 0) {
        JS_SetMemoryLimit(rt, config_.max_memory_mb * 1024 * 1024);
    }

    // Set max stack size
    JS_SetMaxStackSize(rt, config_.max_stack_size);

    // Enable bignum extension
    if (config_.enable_bignum) {
        JS_EnableBignumExt(rt, 1);
    }

    runtime_ = rt;
}

JSRuntime::~JSRuntime() {
    std::lock_guard lock(mutex_);
    for (auto& [id, ctx] : contexts_) {
        ctx.reset();
    }
    contexts_.clear();

    if (runtime_) {
        JS_FreeRuntime(runtime_);
        runtime_ = nullptr;
    }
}

Result<JSContext*> JSRuntime::CreateContext(ResourceID resource_id, std::string_view resource_name) {
    std::lock_guard lock(mutex_);

    if (contexts_.find(resource_id) != contexts_.end()) {
        return ErrorCode::AlreadyExists;
    }

    JSContext* ctx = JS_NewContext(runtime_);
    if (!ctx) return ErrorCode::OutOfMemory;

    auto context = std::make_unique<JSContext>(this, resource_id, resource_name, config_.max_memory_mb * 1024 * 1024);
    context->ctx_ = ctx;

    // Add standard library
    JS_AddIntrinsicBigFloat(ctx);
    JS_AddIntrinsicBigDecimal(ctx);
    JS_AddIntrinsicOperators(ctx);

    // Load six.ts standard library
    // This would be embedded as string
    // JS_Eval(ctx, SIX_TS_SOURCE, strlen(SIX_TS_SOURCE), "<six.ts>", JS_EVAL_TYPE_MODULE);

    JSContext* raw = context.get();
    contexts_[resource_id] = std::move(context);
    return raw;
}

JSContext* JSRuntime::GetContext(ResourceID resource_id) noexcept {
    std::lock_guard lock(mutex_);
    auto it = contexts_.find(resource_id);
    return it != contexts_.end() ? it->second.get() : nullptr;
}

const JSContext* JSRuntime::GetContext(ResourceID resource_id) const noexcept {
    std::lock_guard lock(mutex_);
    auto it = contexts_.find(resource_id);
    return it != contexts_.end() ? it->second.get() : nullptr;
}

void JSRuntime::RemoveContext(ResourceID resource_id) noexcept {
    std::lock_guard lock(mutex_);
    contexts_.erase(resource_id);
}

Result<JSValue> JSRuntime::Execute(ResourceID resource_id, std::string_view code, std::string_view filename) {
    JSContext* ctx = GetContext(resource_id);
    if (!ctx) return ErrorCode::NotFound;

    return ctx->Eval(code, filename);
}

Result<void> JSRuntime::LoadFile(ResourceID resource_id, std::filesystem::path path) {
    JSContext* ctx = GetContext(resource_id);
    if (!ctx) return ErrorCode::NotFound;

    return ctx->EvalFile(path);
}

Result<void> JSRuntime::LoadTypeScript(ResourceID resource_id, std::filesystem::path path) {
    // TypeScript would be transpiled on the fly or pre-compiled
    return LoadFile(resource_id, path);
}

void JSRuntime::RunGC() noexcept {
    JS_RunGC(runtime_);
}

size_t JSRuntime::GetMemoryUsage(ResourceID resource_id) const noexcept {
    auto* ctx = GetContext(resource_id);
    return ctx ? ctx->GetMemoryUsage() : 0;
}

void JSRuntime::SetModuleLoader(ModuleLoader loader) noexcept {
    module_loader_ = std::move(loader);
}

JSRuntime& GetGlobalRuntime() noexcept {
    static JSRuntime instance;
    return instance;
}

} // namespace sixm::scripting::js