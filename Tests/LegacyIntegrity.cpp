#include "SignalFixture.h"
#include "Test.h"
#include "legacy02/Learn.h"
#include "legacy02/reference/Learn.h"
int main() {
    for (double e : {0., .5, 1.})
        for (double w : {0., .5, 1.}) {
            auto old = std::make_unique<legacy02::Engine>();
            auto ref = std::make_unique<reference02::Engine>();
            old->prepare(48000, e, w);
            ref->prepare(48000, e, w);
            for (int b = 0; b < 300; ++b) {
                double l[256], r[256], a[256], c[256];
                for (int i = 0; i < 256; ++i) {
                    auto s = fixture::sample(double(b * 256 + i) / 48000);
                    l[i] = a[i] = s[0];
                    r[i] = c[i] = s[1];
                }
                double *p[]{l, r};
                double *q[]{a, c};
                old->process(p, 2, 256);
                ref->process(q, 2, 256);
                for (int i = 0; i < 256; ++i) {
                    CHECK(l[i] == a[i]);
                    CHECK(r[i] == c[i]);
                }
            }
        }
    auto bypass = std::make_unique<legacy02::Engine>();
    bypass->prepare(48000, 1, 1);
    bypass->stages.eq = bypass->stages.clarity = bypass->stages.polish = bypass->stages.warmth =
        bypass->stages.glue = false;
    double l[512], r[512], original[512];
    for (int i = 0; i < 512; ++i)
        l[i] = r[i] = original[i] = .1 * std::sin(i * .1);
    double *p[]{l, r};
    bypass->process(p, 2, 512);
    for (int i = 0; i < 512; ++i) {
        CHECK(l[i] == original[i]);
        CHECK(r[i] == original[i]);
    }
    std::cout
        << "SUCCESS legacy isolation " << checks
        << " checks; all-enabled diagnostic engine bit-identical to frozen v0.2, all-disabled exact dry\n";
}
