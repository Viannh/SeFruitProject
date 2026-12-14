//! settings.ini templates for the three graphics presets.
//! Balanced is the verified 936p Medium + full draw distance preset shipped in data/7952987A/settings.ini.

use crate::LauncherSettings;

fn picture(s: &LauncherSettings, texture_detail: &str) -> String {
    let fw = if s.frame_warp { "on" } else { "off" };
    format!(
        "[picture]\n\
         frame_rate = {fr}\n\
         upscaler = {up}\n\
         upscaler_mode = {mode}\n\
         upscaler_sharpening = 0.5\n\
         frame_generation = off\n\
         frame_generator = xess\n\
         reflex = boost\n\
         frame_warp = {fw}\n\
         texture_detail = {texture_detail}\n\
         crowd_density = {crowd}\n\
         traffic_density = {traffic}\n\
         motion_blur = off\n\
         first_person = off\n\
         vignette = off\n\
         aim_vignette = off\n\
         dark_edges = off\n\
         heat_haze = off\n",
        fr = s.frame_rate,
        up = s.upscaler,
        mode = s.upscaler_mode,
        crowd = s.crowd_density,
        traffic = s.traffic_density,
    )
}

const LOW: &str = "\
[untested]
; Ray-tracing & shadow trims (keeps main sun shadows & GI intact)
rt_local_shadows = low
rt_lod_light_shadows = off
rt_dynamic_shadows = off
bvh_quality = low
local_shadow_quality = low
shadow_grass_shadows = low
shadow_particle_shadows = off
shadow_long_shadows = off
shadow_soft_shadows = low
shadow_alpha_tinted_shadows = off

; Reflections, lighting, volumetrics & materials (Low)
reflection_quality = low
mirror_quality = low
ssro_sample_count = 1
volumetrics_quality = low
volumetrics_lighting_quality = low
volumetrics_raymarch_resolution_unclamped = off
subsurface_scatter_quality = low
alpha_transmission = low
deepsurface_quality = low
tessellation = low
lens_flares_screen_res_div_exponent = 2

; Foliage, water & effects (Low)
lod_scale = 0.75
grass_lod = 0.5
tree_tessellation_enabled = off
particle_quality = low
decal_quality = low
pom_quality = low
water_tessellation_quality = low
water_reflection_res_x = 512
water_reflection_res_y = 256
water_reflection_ssr = off

; 4-6 GB VRAM entity & texture trims
vrs_enabled = on
small_cull_threshold = 2
ped_max_texture_quality = low
ped_prop_max_texture_quality = low
vehicle_max_texture_quality = low
hair_gpu_memory_budget = low
hair_simulation_quality = low
fur_display_quality = low
vehicle_hd_count = 0
";

const BALANCED: &str = "\
[untested]
; Shadows & Ray-Tracing (Smart Trim for 6GB VRAM headroom at 936p/1080p)
rt_local_shadows = low
rt_lod_light_shadows = off
rt_dynamic_shadows = off
bvh_quality = low
local_shadow_quality = low
shadow_grass_shadows = low
shadow_particle_shadows = off
shadow_long_shadows = off
shadow_soft_shadows = low
shadow_alpha_tinted_shadows = off

; Reflections, lighting, volumetrics & materials (Balanced SSS for realistic HD character skin)
reflection_quality = low
mirror_quality = low
ssro_sample_count = 1
volumetrics_quality = low
volumetrics_lighting_quality = low
volumetrics_raymarch_resolution_unclamped = off
subsurface_scatter_quality = medium
alpha_transmission = low
deepsurface_quality = low
tessellation = low
lens_flares_screen_res_div_exponent = 2

; Full Draw Distance (1.00) & Fast Sharp Streaming (safe under 6GB VRAM)
lod_scale = 1
tex_lod_scale_global = 1
grass_lod = 0.75
small_cull_threshold = 1
max_tex_upgrades_per_frame = 10
texture_streaming_quality = medium
manual_mip_bias = -0.5
tree_tessellation_enabled = off
particle_quality = medium
decal_quality = medium
pom_quality = low
water_tessellation_quality = low
water_reflection_res_x = 512
water_reflection_res_y = 256
water_reflection_ssr = off

; HD Player Character (6GB VRAM safe) + Ampere VRS
vrs_enabled = on
ped_max_texture_quality = high
ped_prop_max_texture_quality = medium
vehicle_max_texture_quality = medium
hair_gpu_memory_budget = medium
hair_simulation_quality = medium
fur_display_quality = low
vehicle_hd_count = 0
";

const HIGH: &str = "\
[untested]
; Shadows & Ray-Tracing (High, needs 8 GB+ VRAM)
rt_local_shadows = medium
rt_lod_light_shadows = on
rt_dynamic_shadows = off
bvh_quality = medium
local_shadow_quality = high
shadow_grass_shadows = medium
shadow_particle_shadows = on
shadow_long_shadows = on
shadow_soft_shadows = high
shadow_alpha_tinted_shadows = on

; Reflections, lighting, volumetrics & materials (High)
reflection_quality = high
mirror_quality = high
ssro_sample_count = 2
volumetrics_quality = high
volumetrics_lighting_quality = medium
volumetrics_raymarch_resolution_unclamped = off
subsurface_scatter_quality = high
alpha_transmission = high
deepsurface_quality = high
tessellation = high
lens_flares_screen_res_div_exponent = 1

; Foliage, water & effects (High)
lod_scale = 1
grass_lod = 1
tree_tessellation_enabled = on
particle_quality = high
decal_quality = high
pom_quality = high
water_tessellation_quality = high
water_reflection_res_x = 1024
water_reflection_res_y = 512
water_reflection_ssr = on

; Entity & texture quality (High)
vrs_enabled = off
small_cull_threshold = 0.5
ped_max_texture_quality = high
ped_prop_max_texture_quality = medium
vehicle_max_texture_quality = high
hair_gpu_memory_budget = medium
hair_simulation_quality = medium
fur_display_quality = medium
vehicle_hd_count = 2
";

pub fn settings_ini(preset: &str, s: &LauncherSettings) -> String {
    let (title, texture, body) = match preset {
        "low" => ("Low VRAM (4-6 GB, trimmed textures/shadows/RT)", "2 levels down", LOW),
        "high" => ("High Quality (8 GB+ VRAM)", "full", HIGH),
        _ => ("Balanced (936p Medium + full draw distance, 6-8 GB VRAM)", "1 level down", BALANCED),
    };
    format!(
        "; SeFruitProject: {title}\n\
         ; Written by SeFruitLauncher when the preset changes. Resolution, upscaler, FPS cap and\n\
         ; frame generation are passed at launch from launcher-settings.json.\n\n\
         {picture}\n{body}",
        picture = picture(s, texture),
    )
}
