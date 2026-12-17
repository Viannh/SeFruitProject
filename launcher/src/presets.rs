//! settings.ini templates for the four verified SeFruitProject graphics presets.

use crate::LauncherSettings;

fn picture(s: &LauncherSettings, texture_detail: &str, sharpening: &str, perf_alerts: &str) -> String {
    let fw = if s.frame_warp { "on" } else { "off" };
    let fg_ini = if s.frame_gen != "off" && s.frame_generator != "xess" {
        s.frame_gen.as_str()
    } else {
        "off"
    };
    format!(
        "[picture]\n\
         frame_rate = {fr}\n\
         upscaler = {up}\n\
         upscaler_mode = {mode}\n\
         upscaler_sharpening = {sharpening}\n\
         frame_generation = {fg_ini}\n\
         frame_generator = {fgen}\n\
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
         heat_haze = off\n\
         perf_alerts = {perf_alerts}\n",
        fr = s.frame_rate,
        up = s.upscaler,
        mode = s.upscaler_mode,
        fgen = s.frame_generator,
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
tex_lod_scale_global = 0.75
tex_lod_scale_buildings = 0.5
tex_lod_scale_objects = 0.5
grass_lod = 0.5
small_cull_threshold = 2
max_tex_upgrades_per_frame = 4
texture_streaming_quality = low
manual_mip_bias = 0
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
ped_max_texture_quality = low
ped_prop_max_texture_quality = low
vehicle_max_texture_quality = low
weapon_max_texture_quality = medium
hair_gpu_memory_budget = low
hair_simulation_quality = low
fur_display_quality = low
vehicle_hd_count = 0
";

const BALANCED: &str = "\
[untested]
; Shadows & Ray-Tracing (Smart Trim for 6-8 GB GPU headroom)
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

; Reflections, lighting, volumetrics & materials (Fast Trim)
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

; Full Draw Distance (1.00) & Controlled VRAM Streaming
lod_scale = 1
tex_lod_scale_global = 1
grass_lod = 0.75
small_cull_threshold = 1
max_tex_upgrades_per_frame = 6
texture_streaming_quality = low
manual_mip_bias = -0.5
tree_tessellation_enabled = off
particle_quality = low
decal_quality = low
pom_quality = low
water_tessellation_quality = low
water_reflection_res_x = 512
water_reflection_res_y = 256
water_reflection_ssr = off

; HD Player Character (ped_max = high) + VRS
vrs_enabled = on
ped_max_texture_quality = high
ped_prop_max_texture_quality = low
vehicle_max_texture_quality = medium
weapon_max_texture_quality = high
hair_gpu_memory_budget = low
hair_simulation_quality = low
fur_display_quality = low
vehicle_hd_count = 0
";

const LOCKDOWN1080: &str = "\
[untested]
; Shadows & Ray-Tracing (Smart Trim for 6 GB 1080p headroom)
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

; Reflections, lighting, volumetrics & materials (6 GB Fast Trim)
reflection_quality = low
mirror_quality = low
ssro_sample_count = 1
volumetrics_quality = low
volumetrics_lighting_quality = low
volumetrics_raymarch_resolution_unclamped = off
subsurface_scatter_quality = high
alpha_transmission = low
deepsurface_quality = low
tessellation = low
lens_flares_screen_res_div_exponent = 2

; Smart Downtown VRAM Lockdown (<5.5 GB: buildings/objects trimmed, near character stays HD)
lod_scale = 0.75
tex_lod_scale_global = 0.75
tex_lod_scale_buildings = 0.5
tex_lod_scale_objects = 0.5
grass_lod = 0.5
small_cull_threshold = 2
max_tex_upgrades_per_frame = 5
texture_streaming_quality = low
manual_mip_bias = -0.5
tree_tessellation_enabled = off
particle_quality = low
decal_quality = low
pom_quality = low
water_tessellation_quality = low
water_reflection_res_x = 512
water_reflection_res_y = 256
water_reflection_ssr = off

; HD Player Character (ped_max = high, SSS = high) + Smart City Vehicle Trim + VRS
vrs_enabled = on
ped_max_texture_quality = high
ped_prop_max_texture_quality = low
vehicle_max_texture_quality = medium
weapon_max_texture_quality = high
hair_gpu_memory_budget = low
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
tex_lod_scale_global = 1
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
weapon_max_texture_quality = high
hair_gpu_memory_budget = medium
hair_simulation_quality = medium
fur_display_quality = medium
vehicle_hd_count = 2
";

pub fn settings_ini(preset: &str, s: &LauncherSettings) -> String {
    let (title, texture, sharpening, perf_alerts, body) = match preset {
        "low" => (
            "Low VRAM (4-6 GB, 720p trimmed textures/shadows/RT)",
            "2 levels down",
            "0.5",
            "off",
            LOW,
        ),
        "lockdown1080" => (
            "1080p Smart Trim (<5.5 GB VRAM lockdown + HD player character)",
            "1 level down",
            "0.65",
            "off",
            LOCKDOWN1080,
        ),
        "high" => (
            "High Quality (8 GB+ VRAM)",
            "full",
            "0.4",
            "auto",
            HIGH,
        ),
        _ => (
            "Balanced (936p Medium + full draw distance, 6-8 GB VRAM)",
            "1 level down",
            "0.5",
            "auto",
            BALANCED,
        ),
    };
    format!(
        "; SeFruitProject: {title}\n\
         ; Written by SeFruitLauncher. Live tweaks in F10 or launcher settings.ini editor are preserved.\n\n\
         {picture}\n{body}",
        picture = picture(s, texture, sharpening, perf_alerts),
    )
}
