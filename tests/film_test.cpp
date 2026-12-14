#include "../bozo/port/sc3_film.h"
#include <cassert>

int main()
{
    using namespace sc3::movies;
    FilmPlacement film;
    const float box[] = {1730, 1860, 2310, 2200};
    assert(film.show(3, box));
    for (int i = 0; i < 4; ++i)
        assert(film.show(3, nullptr));
    assert(!film.show(3, nullptr));
    assert(film.show(3, box));

    FilmPlacement next;
    for (int i = 0; i < 20; ++i)
        assert(next.show(4, nullptr));
    assert(next.rect[0] == 1728 && next.rect[1] == 1824);
    assert(!next.show(5, nullptr));
    assert(!next.show(4, nullptr));

    FilmBands bands;
    float view[4];
    bands.film(2);
    bands.view(view, true);
    assert(view[1] > 0.05f && view[3] < 0.95f);
    bands.view(view, false);
    assert(view[0] == 0 && view[1] == 0 && view[2] == 1 && view[3] == 1);
    bands.film(3);
    bands.view(view, true);
    assert(view[1] < 0.02f);
}
