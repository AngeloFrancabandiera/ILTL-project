#include "timeline.h"

#include "imgui.h"
#include <array>
#include <chrono>

#include <SDL3/SDL.h>

using namespace IntegrityLog;

namespace {

    // color for an event
    struct ColorEntry {
        EventKind kind;
        ImU32 color;
    };


    constexpr std::array<ColorEntry, static_cast<std::size_t>(EventKind::LastEvent)> RAW_COLOR_TABLE = {{
        { EventKind::NoEvent,                         IM_COL32(0,   0,   128, 255) },
        { EventKind::TaskNameRefresh,                 IM_COL32(0,   32,  200, 255) },
        { EventKind::StatusChange_Pended,             IM_COL32(0,   63,  255, 255) },
        { EventKind::StatusChange_Ready,              IM_COL32(0,   128, 32,  255) },
        { EventKind::ContextSwitch_TaskChange,        IM_COL32(0,   200, 0,   255) },
        { EventKind::ContextSwitch_StartPartition,    IM_COL32(16,  200, 64,  255) },
        { EventKind::ContextSwitch_StartMajorFrame,   IM_COL32(16,  220, 100, 255) },
        { EventKind::Interrupt,                       IM_COL32(64,  0,   100, 255) },
        { EventKind::SetClockTime,                    IM_COL32(100, 0,   64,  255) },
        { EventKind::SetClockAlarm,                   IM_COL32(128, 32,  0,   255) },
        { EventKind::SynchronousReceiveClockAlarm,    IM_COL32(128, 16,  64,  255) },
        { EventKind::ReleaseSemaphore,                IM_COL32(128, 128, 0,   255) },
        { EventKind::WaitForSemaphore,                IM_COL32(64,  150, 30,  255) },
        { EventKind::ClearClockAlarmOverruns,         IM_COL32(100, 90,  156, 255) },
        { EventKind::SynchronousSend,                 IM_COL32(200, 60,  30,  255) },
        { EventKind::SynchronousReceive,              IM_COL32(200, 30,  90,  255) },
        { EventKind::WriteIODeviceRegister,           IM_COL32(250, 100, 30,  255) },
        { EventKind::ReadIODeviceRegister,            IM_COL32(250, 30,  100, 255) },
    }};

    constexpr bool validate_color_table() noexcept
    {
        constexpr std::size_t kCount = static_cast<std::size_t>(EventKind::LastEvent);
        bool res = true;

        for (std::size_t i = 0; (i < kCount) && (res == true); ++i)
        {
            if (static_cast<std::size_t>(RAW_COLOR_TABLE[i].kind) != i)
            {
                res = false;
            }
        }

        return res;
    }

    static_assert( validate_color_table(),
                   "EVENT_COLOR_MAP must match every EventKind enumerator in exact declaration order");

    int frame_printed_events = 0;
    int frame_total1_events = 0;

    std::chrono::steady_clock::duration  draw_time = std::chrono::steady_clock::duration::zero();

}  // namespace


TimeLine::TimeLine(  const std::vector<std::unique_ptr<EventsForProcess>>& events_for_processes):
    m_events_for_processes( events_for_processes),
    m_start(0.),
    m_stop(1.),
    m_margin_left(120.0),
    m_dragging_margin( false)
{
}

void TimeLine::set_interval( double start, double stop)
{
    m_start = start;
    m_stop = stop;
}

void TimeLine::on_process_list_changed( void)
{
    int track = 0;
    // rebuild process_ID to track lookup table
    m_process_track_LUT.clear();

    for (const auto& item : m_events_for_processes)
    {
        m_process_track_LUT.insert( {item->process.processId, track});
    }
}

void TimeLine::draw( void)
{
    auto draw_start = std::chrono::steady_clock::now();

    ImGui::SetNextWindowSizeConstraints(
        ImVec2(300.0f, 150.0f),   // min
        ImVec2(FLT_MAX, 950.0f)   // max
    );
    ImGui::Begin("Integrity RTOS events");
    ImGui::Text("Timeline Realtime | From: %.1f s | To: %.2f s | %lu lanes",
                 m_start, m_stop, m_events_for_processes.size());

    double ms = std::chrono::duration<double, std::milli>(draw_time).count();
    ImGui::Text("FPS : %.1f. Last draw time: %.3f. Printed %d events over %d",
                ImGui::GetIO().Framerate, ms, frame_printed_events, frame_total1_events);
    frame_total1_events = 0;
    frame_printed_events = 0;

    ImVec2 mouse_pos = ImGui::GetIO().MousePos;
    ImVec2 canvas_p0 = ImGui::GetCursorScreenPos();
    ImVec2 canvas_sz = ImGui::GetContentRegionAvail();

    mouse_pos.x -= canvas_p0.x;
    mouse_pos.y -= canvas_p0.y;

    ImGui::Text("Mouse at: %0.1f, %0.1f. Dragging: %d", mouse_pos.x, mouse_pos.y, m_dragging_margin);

    canvas_p0 = ImGui::GetCursorScreenPos();
    canvas_sz = ImGui::GetContentRegionAvail();

    if (canvas_sz.x < 50.0f) canvas_sz.x = 50.0f;
    if (canvas_sz.y < 150.0f) canvas_sz.y = 150.0f;
    ImVec2 canvas_p1 = ImVec2(canvas_p0.x + canvas_sz.x, canvas_p0.y + canvas_sz.y);

    ImDrawList* draw_list = ImGui::GetWindowDrawList();

    // background
    draw_list->AddRectFilled(canvas_p0, canvas_p1, IM_COL32(30, 30, 35, 255));
    // border
    draw_list->AddRect(canvas_p0, canvas_p1, IM_COL32(80, 80, 90, 255));

    // mouse capturing area
    ImGui::InvisibleButton("timeline_canvas", canvas_sz);
    bool is_hovered = ImGui::IsItemHovered();
    bool is_active = ImGui::IsItemActive();
    bool is_left_clicked = ImGui::IsMouseDown( ImGuiMouseButton_Left);


    float plot_area_x = canvas_p0.x + m_margin_left;

    if ((is_left_clicked) && (m_dragging_margin))
    {
        m_margin_left = mouse_pos.x;
        ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW);
    }

    if ((mouse_pos.x >= (m_margin_left-5)) && (mouse_pos.x <= (m_margin_left+5)))
    {
        ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW);
        if (is_left_clicked)
        {
            m_dragging_margin = true;
        }
        else
        {
            m_dragging_margin = false;
        }
    }


#if 0
    // --- GESTIONE DELLO ZOOM CON LA ROTELLINA (CENTRATO SUL MOUSE) ---
    if (is_hovered && ImGui::GetIO().MouseWheel != 0.0f) {
        float wheel = ImGui::GetIO().MouseWheel;
        double zoom_factor = 1.15;

        // Salva la posizione X del mouse relativa all'area utile del grafico
        float mouse_x_relative = ImGui::GetIO().MousePos.x - plot_area_x;

        // Calcola il tempo esatto che si trova sotto il mouse prima dello zoom
        double time_under_mouse = m_start + (mouse_x_relative * (m_stop - m_start) / (canvas_sz.x));

        // Applica il fattore di zoom (limitato a un range ragionevole)
        if (wheel > 0.0f) {
            zoom_scale *= zoom_factor;
        } else {
            zoom_scale /= zoom_factor;
        }
        if (zoom_scale < 5.0f)   zoom_scale = 5.0f;     // Zoom min
        if (zoom_scale > 5000.0f) zoom_scale = 5000.0f; // Zoom max

        // Ricalcola l'offset affinché il tempo sotto il mouse rimanga fisso lì
        time_offset = time_under_mouse - (mouse_x_relative / zoom_scale);
        if (time_offset < 0.0) time_offset = 0.0; // Evita tempi negativi
    }
#endif

    // trimmable parameters
    float track_height = 35.0f;
    int lanes = m_events_for_processes.size();

    draw_list->AddLine(
        ImVec2(plot_area_x, canvas_p0.y),
        ImVec2(plot_area_x, canvas_p1.y),
        IM_COL32(70, 70, 80, 255)
    );

    // tracks with events
    for (int p = 0; p < lanes; ++p)
    {
        float y_track_top = canvas_p0.y + (p * track_height);
        float y_track_center = y_track_top + (track_height * 0.5f);

        ProcessIdentifier curr_proc_Id = m_events_for_processes[p]->process.processId;

        if (p > 0) {
            draw_list->AddLine(
                ImVec2(canvas_p0.x, y_track_top),
                ImVec2(canvas_p1.x, y_track_top),
                IM_COL32(50, 50, 60, 150)
            );
        }

        char label[32];
        snprintf(label, sizeof(label), "%s", m_events_for_processes[p]->process.name.data());
        ImVec2 clip_min( canvas_p0.x + 10.0f, y_track_top);
        ImVec2 clip_max( canvas_p0.x + m_margin_left, y_track_top + track_height);

        draw_list->PushClipRect(clip_min, clip_max, true);
        draw_list->AddText( ImVec2(canvas_p0.x + 10.0f, y_track_center - 8.0f), IM_COL32(200, 200, 200, 255), label);
        draw_list->PopClipRect();

        float last_printed_x = -1;

        for (const auto& ev : m_events_for_processes[p]->events) {
            // time to screen x
            float x_pos = plot_area_x + static_cast<float>((ev.timestamp - m_start)) * ((canvas_p1.x - canvas_p0.x) / (m_stop - m_start));

            frame_total1_events++;
            if (abs(x_pos - last_printed_x) < 1.0)
            {
                continue;
            }
            else
            {
                last_printed_x = x_pos;
                frame_printed_events++;
            }

            // check if event is in print range
            if ((x_pos >= plot_area_x) && (x_pos <= canvas_p1.x))
            {
                ImU32 color = RAW_COLOR_TABLE[(int)ev.kind].color;

                //draw_list->AddCircleFilled(ImVec2(x_pos, y_track_center), 8.0f, color);
                draw_list->AddRectFilled(ImVec2(x_pos, y_track_center - 8.0),
                                         ImVec2(x_pos+16.0, y_track_center + 8.0), color);

                // mouse handling
                if (is_hovered)
                {
                    ImVec2 mouse_pos = ImGui::GetIO().MousePos;
                    if (abs(mouse_pos.x - x_pos) < 8.0f && abs(mouse_pos.y - y_track_center) < 12.0f) {
                        ImGui::BeginTooltip();
                        ImGui::Text("Processo: %d", ev.processId);
                        ImGui::Text("Timestamp: %.3f s", ev.timestamp);
                        ImGui::EndTooltip();
                    }
                }
            }
        }
    }

    ImVec2 win_pos = ImGui::GetWindowPos();
    ImVec2 win_size = ImGui::GetWindowSize();
    float bar_h = ImGui::GetFrameHeight();

    ImVec2 bar_min(win_pos.x, win_pos.y + win_size.y - bar_h);
    ImVec2 bar_max(win_pos.x + win_size.x, win_pos.y + win_size.y);

    // background
    draw_list->AddRectFilled(bar_min, bar_max, ImGui::GetColorU32(ImGuiCol_MenuBarBg));
    draw_list->AddLine(bar_min, ImVec2(bar_max.x, bar_min.y), ImGui::GetColorU32(ImGuiCol_Border));

    //
    ImVec2 mouse_rel(ImGui::GetMousePos().x - win_pos.x, ImGui::GetMousePos().y - win_pos.y);
    ImGui::SetCursorScreenPos(ImVec2(bar_min.x + ImGui::GetStyle().WindowPadding.x,
                                bar_min.y + (bar_h - ImGui::GetTextLineHeight()) * 0.5f));
    ImGui::Text(" Pos locale: (%.1f, %.1f)", mouse_rel.x, mouse_rel.y);

    ImGui::End();

    auto draw_stop = std::chrono::steady_clock::now();
    draw_time = draw_stop - draw_start;
}

