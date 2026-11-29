#include "imgui.h"
#include "imgui_impl_sdl3.h"
#include "imgui_impl_sdlgpu3.h"
#include <SDL3/SDL.h>

#include <vector>
#include <fstream>
#include <cstring>

#include "timeline.h"
#include "sdl_bridge.h"
#include "parser.h"



namespace  {

SDL_Window* window = NULL;

bool process_event( const SDL_Event* event);


IntegrityLog::Parser aParser;

void parse_event_file( void);

}

int main(int, char**)
{
   SDL_GPUDevice* gpu_device = NULL;

   SDL_bridge::init();
   gpu_device = SDL_bridge::getDevice();
   window = SDL_bridge::getWindow();

   // 4. Configurazione del contesto di Dear ImGui
   IMGUI_CHECKVERSION();
   ImGui::CreateContext();
   ImGuiIO& io = ImGui::GetIO();
   io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard; // Abilita controlli da tastiera

   // Stile visivo scuro di default
   ImGui::StyleColorsDark();

   // 5. Inizializzazione dei Backend per SDL3 e SDL_GPU3
   ImGui_ImplSDL3_InitForSDLGPU(window);

   ImGui_ImplSDLGPU3_InitInfo init_info = {};
   init_info.Device = gpu_device;
   init_info.ColorTargetFormat = SDL_GetGPUSwapchainTextureFormat(gpu_device, window);
   ImGui_ImplSDLGPU3_Init(&init_info);

   parse_event_file();

   bool processing_events = false;
   bool running = true;

   TimeLine a_time_line( aParser.processes(), aParser.events());
   a_time_line.set_interval( 0.0, 52.0);
   a_time_line.on_process_list_changed();


   // main loop
   while (running) {
      // Gestione degli eventi di input
      SDL_Event event;

      if (processing_events == false)
      {
         if (SDL_WaitEvent(&event))
         {
               running = process_event(&event);
               processing_events = true;
         }
      }
      else
      {
         while (SDL_PollEvent(&event))
         {
               running = process_event(&event);
         }

         processing_events = false;
      }

      // start ImGui Frame
      ImGui_ImplSDLGPU3_NewFrame();
      ImGui_ImplSDL3_NewFrame();
      ImGui::NewFrame();

      {
         a_time_line.draw();
      }

      // Rendering di ImGui
      ImGui::Render();

      // Acquisizione del command buffer e della texture della swapchain per disegnare
      SDL_GPUCommandBuffer* cmdbuf = SDL_AcquireGPUCommandBuffer(gpu_device);
      SDL_GPUTexture* swapchain_texture;
      if (!SDL_WaitAndAcquireGPUSwapchainTexture(cmdbuf, window, &swapchain_texture, nullptr, nullptr))
      {
         SDL_CancelGPUCommandBuffer(cmdbuf);
         continue;
      }

      if (swapchain_texture != nullptr) {
         // Configurazione del target di rendering (Clear color dello schermo)
         SDL_GPUColorTargetInfo color_target_info = {};
         color_target_info.texture = swapchain_texture;
         color_target_info.clear_color = SDL_FColor{ 0.1f, 0.1f, 0.12f, 1.0f }; // Grigio scuro
         color_target_info.load_op = SDL_GPU_LOADOP_CLEAR;
         color_target_info.store_op = SDL_GPU_STOREOP_STORE;

         ImGui_ImplSDLGPU3_PrepareDrawData(ImGui::GetDrawData(), cmdbuf);

         SDL_GPURenderPass* render_pass = SDL_BeginGPURenderPass(cmdbuf, &color_target_info, 1, nullptr);
         ImGui_ImplSDLGPU3_RenderDrawData(ImGui::GetDrawData(), cmdbuf, render_pass);
         SDL_EndGPURenderPass(render_pass);
      }

      // Invio del command buffer alla GPU
      SDL_SubmitGPUCommandBuffer(cmdbuf);
   }

   // 7. Pulizia finale e chiusura
   SDL_WaitForGPUIdle(gpu_device);
   ImGui_ImplSDLGPU3_Shutdown();
   ImGui_ImplSDL3_Shutdown();
   ImGui::DestroyContext();

   SDL_ReleaseWindowFromGPUDevice(gpu_device, window);
   SDL_DestroyGPUDevice(gpu_device);
   SDL_DestroyWindow(window);
   SDL_Quit();

   return 0;
}

namespace {

char buffer[20*1024*1024];


bool process_event( const SDL_Event* event)
{
   bool running = true;

   ImGui_ImplSDL3_ProcessEvent( event);

   if (event->type == SDL_EVENT_QUIT)
   {
      running = false;
   }

   if (event->type == SDL_EVENT_WINDOW_CLOSE_REQUESTED &&
      event->window.windowID == SDL_GetWindowID(window))
   {
      running = false;
   }

   return running;
}


void parse_event_file( void)
{
   aParser.clear();

   #ifdef _WIN32
   std::ifstream file(R"(C:\Users\necom007\Documents\temp\mer\mev_log_task_dump.txt)", std::ios::in);
   const char line_break[2] = {'\n', '\0'};
#else
   std::ifstream file("/media/angelo/Windows7_OS/ANGELO/temp/samples/mev_log_task_dump.txt", std::ios::in);
   const char line_break[3] = {'\r', '\n', '\0'};
#endif

   std::memset( buffer, 0x00, sizeof(buffer));
   file.read( buffer, sizeof(buffer));

   std::string_view buffer_view( buffer, sizeof(buffer));

   size_t start_ofs = 0, end_ofs = 0;

   while (end_ofs != std::string_view::npos)
   {
      end_ofs = buffer_view.find(line_break, start_ofs);

      if (end_ofs > start_ofs)
      {
         aParser.parse_line( buffer_view.substr(start_ofs, end_ofs-start_ofs));
      }
      start_ofs = end_ofs + (sizeof(line_break)-1);
   }
}

}
