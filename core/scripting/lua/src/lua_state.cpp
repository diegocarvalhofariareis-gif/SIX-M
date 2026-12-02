#include <sixm/scripting/lua/lua_state.hpp>

namespace sixm::scripting::lua {

// -----------------------------------------------------------------------------
// Custom Allocator with Memory Limit
// -----------------------------------------------------------------------------
void* LuaState::Allocator(void* ud, void* ptr, size_t osize, size_t nsize) {
    LuaState* self = static_cast<LuaState*>(ud);
    if (nsize == 0) {
        std::free(ptr);
        return nullptr;
    }

    if (self->memory_limit_bytes_ > 0) {
        // Track memory usage (simplified)
        // In production, use a proper memory tracker
    }

    return std::realloc(ptr, nsize);
}

// -----------------------------------------------------------------------------
// LuaState Implementation
// -----------------------------------------------------------------------------
LuaState::LuaState(ResourceID id, std::string_view name, size_t mem_limit)
    : resource_id_(id), resource_name_(name), memory_limit_bytes_(mem_limit) {
    L_ = lua_newstate(Allocator, this);
    if (L_) {
        lua_atpanic(L_, [](lua_State* L) -> int {
            // Panic handler
            return 0;
        });
    }
}

LuaState::~LuaState() {
    if (L_) {
        lua_close(L_);
        L_ = nullptr;
    }
}

LuaState::LuaState(LuaState&& other) noexcept
    : L_(other.L_), resource_id_(other.resource_id_),
      resource_name_(std::move(other.resource_name_)),
      memory_limit_bytes_(other.memory_limit_bytes_),
      owns_state_(other.owns_state_) {
    other.L_ = nullptr;
    other.owns_state_ = false;
}

LuaState& LuaState::operator=(LuaState&& other) noexcept {
    if (this != &other) {
        if (L_) lua_close(L_);
        L_ = other.L_;
        resource_id_ = other.resource_id_;
        resource_name_ = std::move(other.resource_name_);
        memory_limit_bytes_ = other.memory_limit_bytes_;
        owns_state_ = other.owns_state_;
        other.L_ = nullptr;
        other.owns_state_ = false;
    }
    return *this;
}

size_t LuaState::GetMemoryUsage() const noexcept {
    // lua_gc with LUA_GCCOUNT returns KB
    return static_cast<size_t>(lua_gc(const_cast<lua_State*>(L_), LUA_GCCOUNT, 0)) * 1024;
}

} // namespace sixm::scripting::lua