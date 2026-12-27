#include "creative_identity_catalog.hpp"

#include <cassert>
#include <cstddef>

int main()
{
    using ventu::CreativeIdentityGroup;
    using ventu::creativeIdentityCatalog;
    using ventu::creativeIdentityCatalogIsValid;
    using ventu::creativeIdentityEntriesFor;

    assert(creativeIdentityCatalogIsValid());
    assert(creativeIdentityCatalog.size() == 100);

    const auto mogul = creativeIdentityEntriesFor(CreativeIdentityGroup::Mogul);
    assert(mogul.size() == 20);
    assert(mogul.front().id == "mogul-01");
    assert(mogul.front().label == "Tycoon");

    const auto dipset = creativeIdentityEntriesFor(
        CreativeIdentityGroup::GodLevelModernDipsetAnthem);
    assert(dipset.size() == 20);
    assert(dipset.front().label == "God-Tier Modern Dipset Anthem");

    const auto nyc = creativeIdentityEntriesFor(CreativeIdentityGroup::LuxeRawNycAnthem);
    assert(nyc.size() == 20);
    assert(nyc.back().label == "God-Tier Raw New York Sound");

    const auto invalid = creativeIdentityEntriesFor(static_cast<CreativeIdentityGroup>(255));
    assert(invalid.empty());
    return 0;
}
