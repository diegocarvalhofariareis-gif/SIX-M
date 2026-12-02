#pragma once

#include <sixm/exports.h>
#include <sixm/types.hpp>
#include <sixm/shared.hpp>
#include <sixm/result.hpp>
#include <quickjs/quickjs.h>
#include <string>
#include <string_view>
#include <functional>
#include <memory>
#include <unordered_map>
#include <vector>
#include <mutex>
#include <filesystem>

namespace sixm::scripting::js {

// -----------------------------------------------------------------------------
// QuickJS Runtime Manager
// -----------------------------------------------------------------------------
class SIXM_SHARED_API JSRuntime {
public:
    struct Config {
        size_t max_stack_size = 256 * 1024;
        size_t max_memory_mb = 64;
        bool enable_bignum = true;
        bool enable_typed_arrays = true;
        bool enable_proxy = true;
        bool enable_bigint = true;
        std::vector<std::string> disabled_builtins;
    };

    explicit JSRuntime(const Config& config = {});
    ~JSRuntime();

    // Create a new JS context for a resource
    [[nodiscard]] Result<JSContext*> CreateContext(ResourceID resource_id, std::string_view resource_name);

    // Get existing context
    [[nodiscard]] JSContext* GetContext(ResourceID resource_id) noexcept;
    [[nodiscard]] const JSContext* GetContext(ResourceID resource_id) const noexcept;

    // Remove context
    void RemoveContext(ResourceID resource_id) noexcept;

    // Execute code in a resource's context
    [[nodiscard]] Result<JSValue> Execute(ResourceID resource_id, std::string_view code,
                                           std::string_view filename = "<eval>");

    // Load and run a script file
    [[nodiscard]] Result<void> LoadFile(ResourceID resource_id, std::filesystem::path path);

    // Load TypeScript file (compile on the fly)
    [[nodiscard]] Result<void> LoadTypeScript(ResourceID resource_id, std::filesystem::path path);

    // Global configuration
    [[nodiscard]] const Config& GetConfig() const noexcept { return config_; }
    [[nodiscard]] JSRuntime* GetRaw() noexcept { return runtime_; }
    [[nodiscard]] const JSRuntime* GetRaw() const noexcept { return runtime_; }

    // Memory management
    void RunGC() noexcept;
    [[nodiscard]] size_t GetMemoryUsage(ResourceID resource_id) const noexcept;

    // Module loader
    using ModuleLoader = std::function<Result<std::string>(std::string_view)>;
    void SetModuleLoader(ModuleLoader loader) noexcept;

private:
    Config config_;
    JSRuntime* runtime_ = nullptr;
    std::unordered_map<ResourceID, std::unique_ptr<JSContext>> contexts_;
    mutable std::mutex mutex_;
    ModuleLoader module_loader_;
};

// -----------------------------------------------------------------------------
// JS Context Wrapper
// -----------------------------------------------------------------------------
class SIXM_SHARED_API JSContext {
    JSContext* ctx_ = nullptr;
    ResourceID resource_id_;
    std::string resource_name_;
    size_t memory_limit_bytes_ = 64 * 1024 * 1024;

public:
    JSContext() = default;
    explicit JSContext(JSRuntime* rt, ResourceID id, std::string_view name, size_t mem_limit);
    ~JSContext();

    JSContext(const JSContext&) = delete;
    JSContext& operator=(const JSContext&) = delete;
    JSContext(JSContext&& other) noexcept;
    JSContext& operator=(JSContext&& other) noexcept;

    // -------------------------------------------------------------------------
    // Access
    // -------------------------------------------------------------------------
    [[nodiscard]] JSContext* Get() noexcept { return ctx_; }
    [[nodiscard]] const JSContext* Get() const noexcept { return ctx_; }
    [[nodiscard]] explicit operator bool() const noexcept { return ctx_ != nullptr; }

    [[nodiscard]] ResourceID GetResourceId() const noexcept { return resource_id_; }
    [[nodiscard]] const std::string& GetResourceName() const noexcept { return resource_name_; }

    // -------------------------------------------------------------------------
    // Evaluation
    // -------------------------------------------------------------------------
    [[nodiscard]] Result<JSValue> Eval(std::string_view code, std::string_view filename = "<eval>",
                                        int flags = JS_EVAL_TYPE_GLOBAL);
    [[nodiscard]] Result<JSValue> EvalFile(std::filesystem::path path);

    // -------------------------------------------------------------------------
    // Module Support
    // -------------------------------------------------------------------------
    [[nodiscard]] Result<JSValue> LoadModule(std::string_view name);
    [[nodiscard]] Result<void> AddModule(std::string_view name, std::string_view code);

    // -------------------------------------------------------------------------
    // Global Object
    // -------------------------------------------------------------------------
    [[nodiscard]] JSValue GetGlobalObject() noexcept;

    // -------------------------------------------------------------------------
    // Memory
    // -------------------------------------------------------------------------
    void SetMemoryLimit(size_t bytes) noexcept { memory_limit_bytes_ = bytes; }
    [[nodiscard]] size_t GetMemoryUsage() const noexcept;

    // -------------------------------------------------------------------------
    // GC
    // -------------------------------------------------------------------------
    void GC() noexcept;

    // -------------------------------------------------------------------------
    // Exception Handling
    // -------------------------------------------------------------------------
    [[nodiscard]] bool HasException() const noexcept;
    [[nodiscard]] JSValue GetException() noexcept;
    void ClearException() noexcept;

    // -------------------------------------------------------------------------
    // Promise Integration
    // -------------------------------------------------------------------------
    [[nodiscard]] Result<JSValue> AwaitPromise(JSValue promise) noexcept;

}; // class JSContext

// -----------------------------------------------------------------------------
// JS Value Wrapper (RAII)
// -----------------------------------------------------------------------------
class SIXM_SHARED_API JSValue {
    JSContext* ctx_ = nullptr;
    JSValue val_ = JS_UNDEFINED;

public:
    enum class Type { Undefined, Null, Bool, Int32, Float64, String, Symbol, Object, Function, Array, BigInt, BigFloat, BigDecimal };

    JSValue() = default;
    JSValue(JSContext* ctx, JSValue val) : ctx_(ctx), val_(val) {
        if (ctx_ && !JS_IsUndefined(val_) && !JS_IsNull(val_)) {
            JS_DupValue(ctx_, val_);
        }
    }

    ~JSValue() { Reset(); }

    JSValue(const JSValue& other) : ctx_(other.ctx_), val_(other.val_) {
        if (ctx_ && !JS_IsUndefined(val_) && !JS_IsNull(val_)) {
            JS_DupValue(ctx_, val_);
        }
    }

    JSValue& operator=(const JSValue& other) {
        if (this != &other) {
            Reset();
            ctx_ = other.ctx_;
            val_ = other.val_;
            if (ctx_ && !JS_IsUndefined(val_) && !JS_IsNull(val_)) {
                JS_DupValue(ctx_, val_);
            }
        }
        return *this;
    }

    JSValue(JSValue&& other) noexcept : ctx_(other.ctx_), val_(other.val_) {
        other.ctx_ = nullptr;
        other.val_ = JS_UNDEFINED;
    }

    JSValue& operator=(JSValue&& other) noexcept {
        if (this != &other) {
            Reset();
            ctx_ = other.ctx_;
            val_ = other.val_;
            other.ctx_ = nullptr;
            other.val_ = JS_UNDEFINED;
        }
        return *this;
    }

    void Reset() noexcept {
        if (ctx_ && !JS_IsUndefined(val_) && !JS_IsNull(val_)) {
            JS_FreeValue(ctx_, val_);
        }
        ctx_ = nullptr;
        val_ = JS_UNDEFINED;
    }

    // -------------------------------------------------------------------------
    // Access
    // -------------------------------------------------------------------------
    [[nodiscard]] JSContext* GetContext() const noexcept { return ctx_; }
    [[nodiscard]] JSValue GetRaw() const noexcept { return val_; }
    [[nodiscard]] explicit operator bool() const noexcept { return ctx_ != nullptr; }

    // -------------------------------------------------------------------------
    // Type Checks
    // -------------------------------------------------------------------------
    [[nodiscard]] Type GetType() const noexcept;
    [[nodiscard]] bool IsUndefined() const noexcept { return JS_IsUndefined(val_); }
    [[nodiscard]] bool IsNull() const noexcept { return JS_IsNull(val_); }
    [[nodiscard]] bool IsBool() const noexcept { return JS_IsBool(val_); }
    [[nodiscard]] bool IsNumber() const noexcept { return JS_IsNumber(val_); }
    [[nodiscard]] bool IsString() const noexcept { return JS_IsString(val_); }
    [[nodiscard]] bool IsSymbol() const noexcept { return JS_IsSymbol(val_); }
    [[nodiscard]] bool IsObject() const noexcept { return JS_IsObject(val_); }
    [[nodiscard]] bool IsFunction() const noexcept { return JS_IsFunction(ctx_, val_); }
    [[nodiscard]] bool IsArray() const noexcept { return JS_IsArray(ctx_, val_); }
    [[nodiscard]] bool IsBigInt() const noexcept { return JS_IsBigInt(ctx_, val_); }
    [[nodiscard]] bool IsException() const noexcept { return JS_IsException(val_); }

    // -------------------------------------------------------------------------
    // Getters
    // -------------------------------------------------------------------------
    [[nodiscard]] bool ToBool() const noexcept { return JS_ToBool(ctx_, val_); }
    [[nodiscard]] int32_t ToInt32() const noexcept;
    [[nodiscard]] int64_t ToInt64() const noexcept;
    [[nodiscard]] double ToFloat64() const noexcept;
    [[nodiscard]] std::string ToString() const noexcept;
    [[nodiscard]] JSValue GetProperty(std::string_view key) const noexcept;
    [[nodiscard]] JSValue GetProperty(uint32_t index) const noexcept;
    [[nodiscard]] JSValue GetProperty(JSAtom atom) const noexcept;

    // -------------------------------------------------------------------------
    // Setters
    // -------------------------------------------------------------------------
    void SetProperty(std::string_view key, JSValue value) noexcept;
    void SetProperty(uint32_t index, JSValue value) noexcept;
    void SetProperty(JSAtom atom, JSValue value) noexcept;
    void DeleteProperty(std::string_view key) noexcept;

    // -------------------------------------------------------------------------
    // Function Call
    // -------------------------------------------------------------------------
    [[nodiscard]] Result<JSValue> Call(JSValue this_val, std::vector<JSValue> args) const noexcept;

    // -------------------------------------------------------------------------
    // Constructors
    // -------------------------------------------------------------------------
    [[nodiscard]] Result<JSValue> Construct(std::vector<JSValue> args) const noexcept;

    // -------------------------------------------------------------------------
    // Comparison
    // -------------------------------------------------------------------------
    [[nodiscard]] bool StrictEquals(const JSValue& other) const noexcept;

    // -------------------------------------------------------------------------
    // Static Factories
    // -------------------------------------------------------------------------
    static JSValue Undefined(JSContext* ctx) noexcept { return JSValue(ctx, JS_UNDEFINED); }
    static JSValue Null(JSContext* ctx) noexcept { return JSValue(ctx, JS_NULL); }
    static JSValue Bool(JSContext* ctx, bool v) noexcept { return JSValue(ctx, JS_NewBool(ctx, v)); }
    static JSValue Int32(JSContext* ctx, int32_t v) noexcept { return JSValue(ctx, JS_NewInt32(ctx, v)); }
    static JSValue Int64(JSContext* ctx, int64_t v) noexcept { return JSValue(ctx, JS_NewInt64(ctx, v)); }
    static JSValue Float64(JSContext* ctx, double v) noexcept { return JSValue(ctx, JS_NewFloat64(ctx, v)); }
    static JSValue String(JSContext* ctx, std::string_view v) noexcept { return JSValue(ctx, JS_NewStringLen(ctx, v.data(), v.size())); }
    static JSValue Object(JSContext* ctx) noexcept { return JSValue(ctx, JS_NewObject(ctx)); }
    static JSValue Array(JSContext* ctx) noexcept { return JSValue(ctx, JS_NewArray(ctx)); }
    static JSValue Function(JSContext* ctx, JSCFunction func, int argc, const char* name) noexcept;
    static JSValue Promise(JSContext* ctx) noexcept;

}; // class JSValue

// -----------------------------------------------------------------------------
// Global Runtime Access
// -----------------------------------------------------------------------------
JSRuntime& GetGlobalRuntime() noexcept;

} // namespace sixm::scripting::js