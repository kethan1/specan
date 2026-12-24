#pragma once

#include "specan/display/display_pipeline.hpp"
#include "specan/ui/canvas/level_range.hpp"
#include "specan/ui/canvas/palette.hpp"
#include "specan/ui/canvas/shader_canvas.hpp"

namespace specan::ui {

class SpectrumCanvas final : public ShaderCanvas {
    Q_OBJECT

  public:
    explicit SpectrumCanvas(QWidget* parent = nullptr);

    // The frame has to stay valid until the next call. Null shows nothing.
    void set_frame(const DisplayFrame* frame);
    void set_levels(const LevelRange& levels);
    void set_palette(Palette palette);

  private:
    void prepare(QRhiResourceUpdateBatch& updates) override;
    void forget_textures() override;
    void upload_traces(QRhiResourceUpdateBatch& updates);
    void upload_density(QRhiResourceUpdateBatch& updates);

    const DisplayFrame* frame_ = nullptr;
    bool frame_is_uploaded_ = false;
    int columns_ = 0;
    LevelRange levels_;
    Palette palette_ = Palette::thermal;
    bool palette_is_uploaded_ = false;
};

} // namespace specan::ui
