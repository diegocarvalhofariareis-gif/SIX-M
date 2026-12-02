#include <sixm/memory.hpp>
#include <cstring>

namespace sixm {

// RefCounted implementation
RefCounted::~RefCounted() = default;

// -----------------------------------------------------------------------------
// String Interner
// -----------------------------------------------------------------------------
std::string_view StringInterner::Intern(std::string_view str) {
    std::lock_guard lock(mutex_);

    auto it = pool_.find(str);
    if (it != pool_.end()) {
        return it->second;
    }

    storage_.push_back(std::string(str));
    std::string_view view = storage_.back();
    pool_[view] = view;
    return view;
}

std::string_view StringInterner::Intern(const char* str) {
    return Intern(std::string_view(str));
}

size_t StringInterner::Size() const noexcept {
    std::lock_guard lock(mutex_);
    return storage_.size();
}

void StringInterner::Clear() noexcept {
    std::lock_guard lock(mutex_);
    pool_.clear();
    storage_.clear();
}

} // namespace sixm