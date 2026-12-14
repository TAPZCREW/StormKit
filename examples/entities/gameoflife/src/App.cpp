#ifdef STORMKIT_BUILD_MODULES
module App;

import stormkit.gpu;

import Components;
import Systems;
import Constants;
#else
    #include <stormkit/std.hpp>

    #include <stormkit.core.hpp>
    #include <stormkit/Gpu.hpp>

    #include "App.mpp"
    #include "Components.mpp"
    #include "Constants.mpp"
#endif

namespace stdr = std::ranges;

using namespace stormkit;

App::App() = default;

App::~App() {
    ilog("Cleaning");
}

auto App::run([[maybe_unused]] const int argc, [[maybe_unused]] czstring argv[]) -> i32 {
    using Clock = std::chrono::high_resolution_clock;

    using namespace stormkit::literals;

    do_initWindow();

    m_board = image::image {
        { BOARD_SIZE, BOARD_SIZE },
        image::image::Format::RGBA8_UNORM
    };

    auto event_handler = wsi::EventHandler { *m_window };
    event_handler.addCallback(wsi::event_type::closed,
                              [this]([[maybe_unused]]
                                     const wsi::Event& event) { m_window->close(); });
    event_handler.addCallback(wsi::event_type::KEY_RELEASED, [this](const wsi::Event& event) {
        const auto& event_data = as<wsi::keyReleasedEventData>(event.data);

        handleKeyboard(event_data);
    });
    event_handler.addCallback(wsi::event_type::MOUSE_BUTTON_PUSHED, [this](const wsi::Event& event) {
        const auto& event_data = as<wsi::MouseButtonPushedEventData>(event.data);

        handleMouse(event_data);
    });

    m_update_system = &m_entities.add_system<UpdateBoardSystem>(m_board, *m_renderer);

    for (auto i : range(m_board.extent().width * m_board.extent().height)) {
        auto pixel = m_board.pixel(i);
        pixel[0]   = 0_b;
        pixel[1]   = 0_b;
        pixel[2]   = 0_b;
        pixel[3]   = 255_b;
    }

    m_renderer->updateBoard(m_board);

    auto last_tp = Clock::now();
    while (m_window->is_open()) {
        const auto now   = Clock::now();
        const auto delta = now - last_tp;
        last_tp          = now;

        event_handler.update();

        m_entities.step(delta);

        m_renderer->renderFrame();
    }

    return EXIT_SUCCESS;
}

auto App::do_initWindow() -> void {
    const auto window_style = wsi::WindowStyle::ALL;

    m_window = allocate<wsi::Window>(WINDOW_TITLE, math::uextent2 { 800u, 600u }, window_style);

    m_renderer = allocate<Renderer>(*m_window);
}

auto App::handleKeyboard(const stormkit::wsi::keyReleasedEventData& event) -> void {
    using namespace stormkit::literals;

    const auto size = wsi::window::get_primary_monitor_settings().sizes.back();

    switch (event.key) {
        [[unlikely]]
        case wsi::key::escape:
            m_window->close();
            break;
        [[unlikely]]
        case wsi::key::f11:
            if (m_fullscreen_enabled) {
                m_fullscreen_enabled = false;
                m_window->toggle_fullscreen(false);
            } else {
                m_fullscreen_enabled = true;
                m_window->setSize(size);
                m_window->toggle_fullscreen(true);
            }
            break;
        case wsi::key::r:
            for (auto i : range(m_board.extent().width * m_board.extent().height)) {
                auto pixel = m_board.pixel(i);
                pixel[0]   = 0_b;
                pixel[1]   = 0_b;
                pixel[2]   = 0_b;
                pixel[3]   = 255_b;
            }

            m_entities.destroy_all_entities();
            break;
        case wsi::key::space:
            m_is_on_edit_mode = !m_is_on_edit_mode;
            m_update_system->setEditModeEnabled(m_is_on_edit_mode);
            break;
        case wsi::key::aDD: m_update_system->incrementDelta(fsecond { 0.01f }); break;
        case wsi::key::sUBSTRACT: m_update_system->incrementDelta(fsecond { -0.01f }); break;
        default: break;
    }
}

auto App::handleMouse(const stormkit::wsi::MouseButtonPushedEventData& event) -> void {
    if (!m_is_on_edit_mode) [[likely]]
        return;
    if (event.button != wsi::MouseButton::LEFT) return;

    const auto cell_width  = as<f32>(m_window->size().width) / as<f32>(BOARD_SIZE);
    const auto cell_height = as<f32>(m_window->size().height) / as<f32>(BOARD_SIZE);

    const auto x = glm::floor(as<f32>(event.position.x) / cell_width);
    const auto y = glm::floor(as<f32>(event.position.y) / cell_height);

    const auto cells = m_entities.entities_with_component<PositionComponent>();
    const auto it    = stdr::find_if(cells, [&](const auto e) {
        const auto& position = m_entities.getComponent<PositionComponent>(e);

        return position.x == x && position.y == y;
    });

    if (it != stdr::cend(cells)) m_entities.destroy_entity(*it);
    else
        createCell(x, y);
}

auto App::createCell(stormkit::u32 x, stormkit::u32 y) -> void {
    auto  e        = m_entities.make_entity();
    auto& position = m_entities.add_component<PositionComponent>(e);

    position.x = x;
    position.y = y;
}
