#include <sixm/scripting/js/js_context.hpp>
#include <quickjs/quickjs.h>
#include <filesystem>
#include <fstream>

namespace sixm::scripting::js {

// -----------------------------------------------------------------------------
// JSContext Implementation
// -----------------------------------------------------------------------------
JSContext::JSContext(JSRuntime* rt, ResourceID id, std::string_view name, size_t mem_limit)
    : resource_id_(id), resource_name_(name), memory_limit_bytes_(mem_limit) {
    // ctx_ is set by JSRuntime::CreateContext
}

JSContext::~JSContext() {
    if (ctx_) {
        JS_FreeContext(ctx_);
        ctx_ = nullptr;
    }
}

JSContext::JSContext(JSContext&& other) noexcept
    : ctx_(other.ctx_), resource_id_(other.resource_id_),
      resource_name_(std::move(other.resource_name_)),
      memory_limit_bytes_(other.memory_limit_bytes_) {
    other.ctx_ = nullptr;
}

JSContext& JSContext::operator=(JSContext&& other) noexcept {
    if (this != &other) {
        if (ctx_) JS_FreeContext(ctx_);
        ctx_ = other.ctx_;
        resource_id_ = other.resource_id_;
        resource_name_ = std::move(other.resource_name_);
        memory_limit_bytes_ = other.memory_limit_bytes_;
        other.ctx_ = nullptr;
    }
    return *this;
}

Result<JSValue> JSContext::Eval(std::string_view code, std::string_view filename, int flags) {
    JSValue val = JS_Eval(ctx_, code.data(), code.size(), filename.data(), flags);
    if (JS_IsException(val)) {
        JSValue exception = JS_GetException(ctx_);
        const char* err = JS_ToCString(ctx_, exception);
        JS_FreeValue(ctx_, exception);
        return ErrorCode::ScriptError;
    }
    return JSValue(this, val);
}

Result<void> JSContext::EvalFile(std::filesystem::path path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) return ErrorCode::NotFound;

    std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    auto result = Eval(content, path.string());
    return result.IsSuccess() ? Success() : result.error();
}

Result<JSValue> JSContext::LoadModule(std::string_view name) {
    JSValue val = JS_Eval(ctx_, "", 0, name.data(), JS_EVAL_TYPE_MODULE);
    if (JS_IsException(val)) {
        JS_FreeValue(ctx_, val);
        return ErrorCode::NotFound;
    }
    return JSValue(this, val);
}

Result<void> JSContext::AddModule(std::string_view name, std::string_view code) {
    // Store module for loader
    // In production, use JS_SetModuleLoaderFunc
    return Success();
}

JSValue JSContext::GetGlobalObject() noexcept {
    return JSValue(this, JS_GetGlobalObject(ctx_));
}

size_t JSContext::GetMemoryUsage() const noexcept {
    size_t used = 0;
    JS_ComputeMemoryUsage(ctx_, &used);
    return used;
}

void JSContext::GC() noexcept {
    JS_RunGC(JS_GetRuntime(ctx_));
}

bool JSContext::HasException() const noexcept {
    return JS_IsException(JS_GetException(ctx_));
}

JSValue JSContext::GetException() noexcept {
    return JSValue(this, JS_GetException(ctx_));
}

void JSContext::ClearException() noexcept {
    JS_FreeValue(ctx_, JS_GetException(ctx_));
}

Result<JSValue> JSContext::AwaitPromise(JSValue promise) noexcept {
    // QuickJS doesn't have built-in await, would need custom implementation
    return ErrorCode::NotImplemented;
}

} // namespace sixm::scripting::js