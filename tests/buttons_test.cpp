#include "../bozo/port/sc3_buttons.h"
#include <cassert>

int main()
{
    using namespace sc3::buttons;
    for (unsigned i = 0; i < 5; ++i)
        assert(parse(names[i]) == static_cast<Choice>(i));
    assert(parse("") == Choice::Game);
    assert(parse("unknown") == Choice::Game);
    assert(parse("ps") == Choice::PlayStation);
    assert(parse("nintendo") == Choice::Switch);
    for (Kind controller : {Kind::PlayStation, Kind::Xbox, Kind::Switch})
    {
        assert(resolve(Choice::Auto, controller) == controller);
        assert(resolve(Choice::PlayStation, controller) == Kind::PlayStation);
        assert(resolve(Choice::Switch, controller) == Kind::Switch);
        assert(resolve(Choice::Xbox, controller) == Kind::Xbox);
    }

    assert(identify(0x001231d718000180ull, "elf/4af170", 0x12a0) == Page::Buttons);
    assert(identify(0x0012e8d718000180ull, "elf/4b4970", 0x12a0) == Page::Buttons);
    assert(identify(0x001341d718000180ull, "elf/4b4d30", 0x12a0) == Page::Buttons);
    assert(identify(0x001230efc0000900ull, "elf/4763b0", 0x38dc0) == Page::Font);
    assert(identify(0x001340efc0000900ull, "elf/47bf70", 0x38dc0) == Page::Font);
    assert(identify(0x001340eff0000900ull, "elf/47bf70", 0x38dc0) == Page::Other);
    assert(identify(0x001231d718000180ull, "/2/7", 0x12a0) == Page::Other);
    assert(identify(0x001231d718000180ull, "elf/4af170", 0x38dc0) == Page::Other);

    for (int x = 68; x < 244; x += 22)
        assert(dpad(x, 670, x + 20, 694));
    assert(!dpad(46, 670, 66, 694));
    assert(!dpad(244, 670, 264, 694));
    assert(!dpad(68, 644, 88, 668));
    assert(!dpad(68, 696, 88, 720));
    assert(!dpad(68, 670, 110, 694));
    assert(!dpad(68, 670, 68, 694));
}
