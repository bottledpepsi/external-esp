// No skins in the host tests: the avatar placeholder (a letter) is what gets drawn.
#include "SkinCache.h"

namespace SkinCache
{
    void Start() {}
    void Stop() {}
    void Request(const std::string&, const std::string&) {}
    std::shared_ptr<const Image> Get(const std::string&) { return nullptr; }
}
