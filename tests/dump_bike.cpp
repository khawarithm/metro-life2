// Utilitas pengembangan: tulis segitiga model motor ke berkas biner (x y z r g b per verteks) untuk dirender di Python.
#include <cstdio>
#include <cstdlib>
#include "../app/src/main/cpp/bike.h"
int main(int argc, char** argv) {
    int body = argc > 1 ? atoi(argv[1]) : 0, exh = argc > 2 ? atoi(argv[2]) : 0, wheel = argc > 3 ? atoi(argv[3]) : 0, neon = argc > 4 ? atoi(argv[4]) : 0;
    BikeCfg c; c.body = body; c.exh = exh; c.wheel = wheel; c.bore = 3; c.neon = neon ? 0x3d7bff : 0; c.box = body == 0;
    if (body != 0) c.col[C_BODY] = 0xe8e8f0; if (body != 0) c.col[C_RIM] = 0xff7a1a;
    BikeModel mdl = buildBike(c, 0, false, false, 0, 0);
    FILE* f = fopen(argc > 5 ? argv[5] : "bike.bin", "wb");
    auto dump = [&](const Mesh& m, M4 xf) {
        for (size_t k = 0; k + 2 < m.i.size(); k += 3) for (int j = 0; j < 3; j++) {
            const Vtx& v = m.v[m.i[k + j]]; V3 p = xf.pt({v.p[0], v.p[1], v.p[2]}); float o[6] = {p.x, p.y, p.z, v.c[0] * 255, v.c[1] * 255, v.c[2] * 255}; fwrite(o, 4, 6, f);
        }
    };
    dump(mdl.body, M4()); for (int w = 0; w < 2; w++) dump(mdl.wheel[w], M4::T({0, mdl.wr[w], mdl.wz[w]}));
    if (!mdl.glow.empty()) dump(mdl.glow, M4());
    fclose(f); printf("verteks: body=%zu w0=%zu w1=%zu\n", mdl.body.v.size(), mdl.wheel[0].v.size(), mdl.wheel[1].v.size());
}
