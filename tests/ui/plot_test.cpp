// Draws with the graphics interface of the system: Direct3D, Metal or OpenGL.

#include <QApplication>
#include <QImage>
#include <QRhiWidget>
#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <cmath>

#include "specan/display/display_pipeline.hpp"
#include "specan/testing/layouts.hpp"
#include "specan/ui/plot/spectrum_plot.hpp"
#include "specan/ui/plot/waterfall_plot.hpp"

using namespace specan;
using namespace specan::ui;

namespace {

constexpr int WIDTH = 160;
constexpr int HEIGHT = 100;
constexpr LevelRange LEVELS{.bottom_db = -100.0, .top_db = 0.0};

// A spectrum of -80 dB whose right half is at -20 dB.
class Fixture {
  public:
    Fixture() {
        const auto layout = test::coarse_layout();
        std::vector<float> power(layout->bin_count, 1e-8F);
        std::fill(power.begin() + layout->bin_count / 2, power.end(), 1e-2F);

        pipeline_.apply({.viewport = {.columns = WIDTH}});
        pipeline_.begin(layout);
        pipeline_.update(0, power);
        pipeline_.end_sweep(std::chrono::steady_clock::now());
        pipeline_.flush({});
        frame = pipeline_.take_frame();
    }

    // Returns what the graphics card draws, without the labels.
    template <typename Plot> [[nodiscard]] QImage draw(Plot& plot) const {
        plot.set_levels(LEVELS);
        plot.set_frame(frame);
        auto* canvas = plot.template findChild<QRhiWidget*>();
        canvas->resize(WIDTH, HEIGHT);
        QImage image = canvas->grabFramebuffer();
#ifdef Q_OS_LINUX
        if (image.isNull()) {
            SKIP("OpenGL needs a display.");
        }
#endif
        REQUIRE_FALSE(image.isNull());
        return image;
    }

  private:
    int argc_ = 0;
    QApplication app_{argc_, nullptr};
    DisplayPipeline pipeline_;

  public:
    const DisplayFrame* frame = nullptr;
    ViewState view;
};

} // namespace

TEST_CASE("the trace is drawn at its level", "[plot]") {
    Fixture fixture;
    SpectrumPlot plot(fixture.view);
    const QImage image = fixture.draw(plot);

    // Where a column is brightest, in percent from the top.
    const auto trace_at = [&image](int x) {
        int brightest = 0;
        for (int y = 1; y < image.height(); ++y) {
            if (image.pixelColor(x, y).lightness() > image.pixelColor(x, brightest).lightness()) {
                brightest = y;
            }
        }
        return 100 * brightest / image.height();
    };
    CHECK(std::abs(trace_at(image.width() / 4) - 80) <= 2);
    CHECK(std::abs(trace_at(image.width() * 3 / 4) - 20) <= 2);
}

TEST_CASE("the waterfall starts at the top", "[plot]") {
    Fixture fixture;
    WaterfallPlot plot(fixture.view);
    const QImage image = fixture.draw(plot);

    const int weak = image.pixelColor(image.width() / 4, 0).lightness();
    const int strong = image.pixelColor(image.width() * 3 / 4, 0).lightness();
    const int empty = image.pixelColor(image.width() * 3 / 4, image.height() - 1).lightness();
    CHECK(strong > weak + 50);
    CHECK(strong > empty + 50);
}
