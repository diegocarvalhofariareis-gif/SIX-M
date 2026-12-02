#include <sixm/scripting/js/js_value.hpp>
#include <quickjs/quickjs.h>
#include <string>

namespace sixm::scripting::js {

// -----------------------------------------------------------------------------
// JSValue Implementation
// -----------------------------------------------------------------------------
JSValue::JSValue(JSContext* ctx, JSValue val) : ctx_(ctx), val_(val) {
    if (ctx_ && !JS_IsUndefined(val_) && !JS_IsNull(val_)) {
        JS_DupValue(ctx_, val_);
    }
}

JSValue::~JSValue() {
    Reset();
}

JSValue::JSValue(const JSValue& other) : ctx_(other.ctx_), val_(other.val_) {
    if (ctx_ && !JS_IsUndefined(val_) && !JS_IsNull(val_)) {
        JS_DupValue(ctx_, val_);
    }
}

JSValue& JSValue::operator=(const JSValue& other) {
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

JSValue::JSValue(JSValue&& other) noexcept : ctx_(other.ctx_), val_(other.val_) {
    other.ctx_ = nullptr;
    other.val_ = JS_UNDEFINED;
}

JSValue& JSValue::operator=(JSValue&& other) noexcept {
    if (this != &other) {
        Reset();
        ctx_ = other.ctx_;
        val_ = other.val_;
        other.ctx_ = nullptr;
        other.val_ = JS_UNDEFINED;
    }
    return *this;
}

void JSValue::Reset() noexcept {
    if (ctx_ && !JS_IsUndefined(val_) && !JS_IsNull(val_)) {
        JS_FreeValue(ctx_, val_);
    }
    ctx_ = nullptr;
    val_ = JS_UNDEFINED;
}

JSValue::Type JSValue::GetType() const noexcept {
    if (JS_IsUndefined(val_)) return Type::Undefined;
    if (JS_IsNull(val_)) return Type::Null;
    if (JS_IsBool(val_)) return Type::Bool;
    if (JS_IsNumber(val_)) return JS_IsInteger(val_) ? Type::Int32 : Type::Float64;
    if (JS_IsString(val_)) return Type::String;
    if (JS_IsSymbol(val_)) return Type::Symbol;
    if (JS_IsObject(val_)) {
        if (JS_IsFunction(ctx_, val_)) return Type::Function;
        if (JS_IsArray(ctx_, val_)) return Type::Array;
        return Type::Object;
    }
    if (JS_IsBigInt(ctx_, val_)) return Type::BigInt;
    if (JS_IsBigFloat(ctx_)) return Type::BigFloat;
    if (JS_IsBigDecimal(ctx_)) return Type::BigDecimal;
    return Type::Undefined;
}

bool JSValue::IsUndefined() const noexcept { return JS_IsUndefined(val_); }
bool JSValue::IsNull() const noexcept { return JS_IsNull(val_); }
bool JSValue::IsBool() const noexcept { return JS_IsBool(val_); }
bool JSValue::IsNumber() const noexcept { return JS_IsNumber(val_); }
bool JSValue::IsString() const noexcept { return JS_IsString(val_); }
bool JSValue::IsSymbol() const noexcept { return JS_IsSymbol(val_); }
bool JSValue::IsObject() const noexcept { return JS_IsObject(val_); }
bool JSValue::IsFunction() const noexcept { return JS_IsFunction(ctx_, val_); }
bool JSValue::IsArray() const noexcept { return JS_IsArray(ctx_, val_); }
bool JSValue::IsBigInt() const noexcept { return JS_IsBigInt(ctx_, val_); }
bool JSValue::IsException() const noexcept { return JS_IsException(val_); }

bool JSValue::ToBool() const noexcept { return JS_ToBool(ctx_, val_); }

int32_t JSValue::ToInt32() const noexcept {
    int32_t v;
    JS_ToInt32(ctx_, &v, val_);
    return v;
}

int64_t JSValue::ToInt64() const noexcept {
    int64_t v;
    JS_ToInt64(ctx_, &v, val_);
    return v;
}

double JSValue::ToFloat64() const noexcept {
    double v;
    JS_ToFloat64(ctx_, &v, val_);
    return v;
}

std::string JSValue::ToString() const noexcept {
    const char* s = JS_ToCString(ctx_, val_);
    std::string result = s ? s : "";
    if (s) JS_FreeCString(ctx_, s);
    return result;
}

JSValue JSValue::GetProperty(std::string_view key) const noexcept {
    JSAtom atom = JS_NewAtom(ctx_, key.data());
    JSValue result = JS_GetProperty(ctx_, val_, atom);
    JS_FreeAtom(ctx_, atom);
    return JSValue(ctx_, result);
}

JSValue JSValue::GetProperty(uint32_t index) const noexcept {
    JSValue result = JS_GetPropertyUint32(ctx_, val_, index);
    return JSValue(ctx_, result);
}

JSValue JSValue::GetProperty(JSAtom atom) const noexcept {
    JSValue result = JS_GetProperty(ctx_, val_, atom);
    return JSValue(ctx_, result);
}

void JSValue::SetProperty(std::string_view key, JSValue value) noexcept {
    JSAtom atom = JS_NewAtom(ctx_, key.data());
    JS_SetProperty(ctx_, val_, atom, value.val_);
    JS_FreeAtom(ctx_, atom);
}

void JSValue::SetProperty(uint32_t index, JSValue value) noexcept {
    JS_SetPropertyUint32(ctx_, val_, index, value.val_);
}

void JSValue::SetProperty(JSAtom atom, JSValue value) noexcept {
    JS_SetProperty(ctx_, val_, atom, value.val_);
}

void JSValue::DeleteProperty(std::string_view key) noexcept {
    JSAtom atom = JS_NewAtom(ctx_, key.data());
    JS_DeleteProperty(ctx_, val_, atom, 0);
    JS_FreeAtom(ctx_, atom);
}

Result<JSValue> JSValue::Call(JSValue this_val, std::vector<JSValue> args) const noexcept {
    std::vector<JSValue> argv;
    argv.reserve(args.size());
    for (auto& arg : args) {
        argv.push_back(arg.val_);
    }

    JSValue result = JS_Call(ctx_, val_, this_val.val_, static_cast<int>(argv.size()), argv.data());
    if (JS_IsException(result)) {
        JS_FreeValue(ctx_, result);
        return ErrorCode::ScriptError;
    }
    return JSValue(ctx_, result);
}

Result<JSValue> JSValue::Construct(std::vector<JSValue> args) const noexcept {
    std::vector<JSValue> argv;
    argv.reserve(args.size());
    for (auto& arg : args) {
        argv.push_back(arg.val_);
    }

    JSValue result = JS_CallConstructor(ctx_, val_, static_cast<int>(argv.size()), argv.data());
    if (JS_IsException(result)) {
        JS_FreeValue(ctx_, result);
        return ErrorCode::ScriptError;
    }
    return JSValue(ctx_, result);
}

bool JSValue::StrictEquals(const JSValue& other) const noexcept {
    return JS_StrictEq(ctx_, val_, other.val_);
}

JSValue JSValue::Function(JSContext* ctx, JSCFunction func, int argc, const char* name) noexcept {
    return JSValue(ctx, JS_NewCFunction(ctx, func, name, argc));
}

JSValue JSValue::Promise(JSContext* ctx) noexcept {
    JSValue resolving_funcs[2];
    JSValue promise = JS_NewPromiseCapability(ctx, resolving_funcs);
    // Store resolving functions for later use
    return JSValue(ctx, promise);
}

} // namespace sixm::scripting::js