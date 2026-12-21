"""Windows UCRT64 regression runner, against the checked-out production source."""
from pathlib import Path
import argparse, json, os, re, shutil, subprocess, shlex

h = Path(__file__).resolve().parent
root = h.parents[1]
plugin = root/'Source/3rdParty/mupen64plus-video-GLideN64/src'
gl = plugin/'Graphics/OpenGLContext'
out = h/'results'
out.mkdir(exist_ok=True)
args = argparse.ArgumentParser()
args.add_argument('--gpu', action='store_true')
args.add_argument('--rotation-regression', action='store_true',
                  help='Require --gpu and check additional angles for backdrop coverage in both eyes.')
args.add_argument('--only', help='Comma-separated registered fixture names; no silent omissions.')
args.add_argument('--keep-going', action='store_true', help='Record every failure and return nonzero after all requested fixtures.')
options = args.parse_args()
if options.rotation_regression and not options.gpu:
    args.error('--rotation-regression requires --gpu')
compiler = shutil.which('g++')
if not compiler:
    raise SystemExit('Run in MSYS2 UCRT64 with g++ on PATH.')
env = dict(os.environ, RMG_XR_SHARED_2D='1', RMG_XR_LEGACY_2D='1')
includes = [root/'Source/RMG/XR', h, gl, plugin, plugin/'inc']
common = [compiler, '-std=c++17', '-DMUPENPLUSAPI', '-DOS_WINDOWS',
          *['-I'+str(p) for p in includes]]
cpu = ['triangle_classification','presentation_icons','clamped_hud','relief_panel','encoded_camera_ui','source_band','live_mode','room_light','raster_screen_material','orthographic_faces','orthographic_props','orthographic_layers','scrolling_ortho_ui','orthographic_world','cinematic_environment','model_backdrop_admission','complete_raster_canvas','model_backdrop','rsp_task_compat','core_timing','world_aim_surface','primitive_depth_images','local_affine_map','readonly_primitive_hud','source_world_phase','offset_sky','camera_screen_parity','inset_base','raster_intro','foreground_image_rows','readonly_depth_text','forced_pixel_ui','stage_overlay','cpu_raster_menu','cpu_raster_writers','cpu_source_writers','cpu_canvas_audit','cpu_ortho_canvas','near_clip_ui','coordinate_banks','raster_text_menu','deferred_raster_clear','target_raster_phase','screen_attachments','camera_backdrop_scissor','primitive_raster_anchor','primitive_surface_admission','screen_depth_admission', 'screen_depth_geometry', 'camera_backdrop', 'shader_family', 'dpad_toggle_gesture', 'controls_reset_gesture', 'fixed_world_input', 'scene_camera_lock', 'quest_world_grab', 'mixed_reality', 'quest_resize', 'cylindrical_sky', 'secondary_scene_viewport', 'affine_menu_model', 'late_raster_rows', 'quest_controllers', 'presented_bitmap', 'hunter_profile', 'shared_canvas_fill', 'fading_sky_layer', 'dma_menu_stage', 'wrapped_raster_sky', 'depth_tested_pixel_ui', 'line_geometry', 'mixed_raster_sky', 'hud_blend', 'hud_interleave', 'shifted_pixel_ui', 'world_lens_scale', 'standalone_sbs', 'depth_volume', 'homogeneous_ortho_ui', 'reserved_ui_band', 'cached_stereo_policy', 'separate_color_copy', 'predepth_copy_background', 'pure_raster_menu', 'source_surround', 'explicit_backdrop', 'staged_presentation', 'far_canvas_stability', 'far_canvas', 'viewport_placement', 'flat_repeat','raster_panorama','vr_fixes','banjo_visibility_profile', 'projective_sky', 'projection_inverse', 'raster_environment', 'sparse_sphere', 'sparse_motion', 'sparse_sky', 'environment_mesh', 'frame_wait', 'tiled_panorama', 'cpu_presentation', 'dma_ui', 'dma_projection', 'ortho_panel', 'native_depth', 'modified_canvas', 'modified_raster', 'triangle_evidence', 'forced_projection', 'conker_cull', 'conker_sky', 'frame_environment', 'clip_environment', 'perf_timing', 'element_capture_policy', 'uniform_locations',  'lifecycle', 'centering',  'eu_billboards',

          'shared_2d', 'shared_raster', 'screen_object_history', 'desktop_destination', 'homogeneous_ui', 'source_epoch', 'scene_surface',
       'shared_mesh', 'shared_only', 'backdrop_phase', 'raster_units', 'inspector', 'inspector_routes', 'source_raster', 'pixel_mesh', 'source_image_background', 'canvas_history', 'local_cursor', 'gradient_band']
cpu.extend(['planar_mini_map','overscan_pixel_panel','target_outline','inset_pixel_panel','readonly_coplanar','translated_vector_hud','modified_image_canvas','encoded_unit_banks','depth_raster_image','reset_groups','auto_frame_cost','native_pair_cache','idle_submission','frame_cadence','uniform_hot_path','projection_factor_cache','split_raster_base','coplanar_cost','resident_raster','stereo_window','camera_origin_image','source_composition','clipped_image_rows','camera_instrument','native_eye_cull','source_completion', 'callback_logging', 'world_aperture_ui', 'reserved_sampled_hud', 'sampled_panel_ui', 'scaled_panel_ui'])
gpu = ['target_cursor_gpu','native_pair_gpu','split_raster_base_gpu','viewport_depth_gpu','source_band_copy_gpu','silhouette_depth_gpu','room_light_gpu','orthographic_faces_gpu','orthographic_props_gpu','orthographic_shadow_gpu','orthographic_world_gpu','model_backdrop_gpu','stereo_window_gpu','eye_raster_gpu','camera_screen_parity_gpu','screen_attachments_gpu','source_depth_mask_gpu','primitive_raster_gpu','screen_original_w_gpu','primitive_surface_gpu','primitive_depth_cup_gpu','screen_depth_surface_gpu','screen_depth_geometry_gpu','cached_color_depth_gpu', 'primitive_clip_depth_gpu', 'cylindrical_cap_gpu', 'quest_resize_panel_gpu', 'hud_interleave_gpu', 'world_lens_scale_gpu', 'standalone_sbs_gpu', 'depth_volume_gpu', 'desktop_mirror_gpu', 'planar_strip_gpu', 'source_surround_gpu', 'flat_repeat_gpu','raster_panorama_gpu','cloud_overscan_gpu', 'projective_sky_gpu','sparse_field_off_gpu', 'sparse_field_gpu', 'environment_canvas_gpu', 'environment_mesh_gpu', 'tiled_panorama_gpu', 'hud_alpha_gpu', 'paper_hud_gpu',
       'paper_utility_gpu', 'paper_complex_gpu', 'paper_box_gpu',
        'screen_geometry_gpu', 'zelda_hud_gpu',
       'eye_veil_gpu',  'zelda_button_gpu', 'shared_hud_gpu',
       'shared_backdrop_gpu', 'raster_menu_gpu', 'source_epoch_gpu']
cpu.append('gca_input')
flags = []
gpu.append('native_shade_gpu')
gpu.append('cold_flat_vr_gpu')
cpu.append('planning_canvas')
cpu.append('raster_dot_coverage')
cpu.append('game_camera_zoom')
cpu.append('frame_exchange')
if options.gpu:
    q = subprocess.run(['pkg-config', '--cflags', '--libs', 'Qt6OpenGL'],
                       env=env, capture_output=True, text=True, check=True)
    flags = [x.replace('/C/', 'C:/').replace('/c/', 'C:/')
             for x in shlex.split(q.stdout)]
results = []
selected = cpu + (gpu if options.gpu else [])
if options.only:
    requested = options.only.split(',')
    unknown = set(requested) - set(selected)
    if unknown: args.error('Unregistered or disabled fixtures: ' + ', '.join(sorted(unknown)))
    selected = list(dict.fromkeys(requested))
for suffix in selected:
    if suffix == 'model_backdrop_admission':
        for drawer in ('opengl_BufferedDrawer.cpp','opengl_UnbufferedDrawer.cpp'):
            code=(gl/drawer).read_text()
            start=code.index('void '+('BufferedDrawer' if 'Buffered' in drawer else 'UnbufferedDrawer')+'::drawRects(')
            block=code[start:code.index('\nvoid ',start+5)]
            assert block.index('BeginSourceEpoch()') < block.index('ObserveModelBackdropRect(_params)') < block.index('native_stereo_probe::DrawPair('), 'Actual rectangle clear/effect observation missing or ordered before source reset: '+drawer
    if suffix == 'live_mode':
        host=(root/'Source/RMG/VidExt.cpp').read_text();at=host.index('const int requestedMode=XR::TakeLiveModeRequest()');block=host[at:host.index('if (l_OpenXRContext.IsInitialized()',at)]
        assert block.index('l_OpenXRContext.Shutdown()')<block.index('l_OpenXRContext.Initialize(')
        assert 'l_StandaloneSbsEnvironment.End()' not in block, 'Shader preparation must survive Flat/VR transitions'
        assert 'DesktopEyes::State modeState' in block and 'modeGl->glDepthMask(modeDepthMask)' in block
        context = (root/'Source/RMG/XR/OpenXRContext.cpp').read_text()
        init = context.split('bool OpenXRContext::Initialize(', 1)[1].split('void OpenXRContext::Shutdown(', 1)[0]
        reset = context.split('void OpenXRContext::ResetLiveSettings()', 1)[1].split('\n}', 1)[0]
        for call in ('active.store(0', 'SetLiveStereoWindow(', 'SetLiveGameCameraLock(', 'SetLiveMixedReality(', 'InvalidateQuestSizingLocked('):
            assert call in reset, 'Missing per-ROM reset of ' + call
        for path in init.split('if(impl->standaloneSbs){', 1)[1].split('if (impl->gl == nullptr', 1):
            assert path.index('InstallDirectBridge()') < path.index('active.store(configuredMode'), 'Publish only after initialization'
    if suffix == 'room_light':
        for drawer in ('opengl_BufferedDrawer.cpp','opengl_UnbufferedDrawer.cpp'):
            code=(gl/drawer).read_text();at=code.index('void '+('BufferedDrawer' if 'Buffered' in drawer else 'UnbufferedDrawer')+'::drawRects(');block=code[at:code.index('\nvoid ',at+5)]
            assert block.index('ScreenAttachmentScope')<block.index('DrawPair(false'), drawer
    if suffix == 'resident_raster':
        def require(source, pattern, message):
            code = re.sub(r'(?m)^[ \t]*//[^\n]*', '', source)
            if not re.search(pattern, code):
                raise AssertionError('Nintendo startup backdrop: ' + message)

        framebuffer = (plugin/'FrameBuffer.cpp').read_text()
        require(framebuffer, r'm_overscan\.draw\([^;]+;\s*wnd\.swapBuffers\(pNextBuffer\s*\?\s*nullptr\s*:\s*pBuffer\)',
                'publish the actual single allocation copied to the desktop')
        display = (plugin/'DisplayWindow.cpp').read_text()
        require(display, r'RMGXR_NativeStereo_PublishRasterFrame\(presented\);\s*_swapBuffers\(\)',
                'forward the displayed allocation before the host presents')
        bridge = (gl/'opengl_ContextImpl.cpp').read_text()
        require(bridge, r'PublishFrame\(false,\s*presented\)', 'forward the displayed allocation through the renderer bridge')
        canvas = (gl/'NativeCpuCanvas.inl').read_text()
        title = canvas.split('inline bool PresentedResidentTitleCard', 1)[1].split('inline bool CompleteResidentRaster', 1)[0]
        require(title, r'buffer->m_rmgxrResidentRaster\.TitleCard\(', 'classify the passed framebuffer')
        require(title, r'buffer->m_rmgxrResidentRaster\.paperLogo\s*\|\|', 'a stamped logo frame can include original curtain geometry')
        require(canvas, r'surface\.Clear\(VI\.width,h\);\s*surface\.ObservePaperLogo\(PaperLogoMode\(\),true\)',
                'stamp the written allocation during the verified logo clear')
        assert not re.search(r'gSharedPhase|gDP\.|VI_ORIGIN|findBuffer', title), (
            'Nintendo startup backdrop: next-frame drawing state must not veto the displayed card')
        renderer = (gl/'RMGXRNativeStereoProbe.h').read_text()
        require(renderer, r'gPresentedResidentTitleCard\s*=\s*PresentedResidentTitleCard\(presented\)[^;]*;\s*gPresentedPaperStart\s*=[^;]*;'
                          r'\s*gPresentedPaperPause\s*=\s*!force\s*&&\s*paper_dialogue::PauseScreen\([^;]*;\s*'
                          r'if\s*\(\s*!force\s*&&\s*!alreadyDeferred\s*&&\s*!gPresentedResidentTitleCard\s*&&\s*!gPresentedPaperStart\s*&&\s*!gPresentedPaperPause\s*&&\s*'
                          r'gMixedRealityMode==1[^{]*\{[^}]*gMrRasterMenu\.PendingSky\(',
                'recognize the displayed card before holding a verified split sky for one VI')
        require(renderer, r'if\s*\(\s*!force\s*&&\s*!gPresentedResidentTitleCard\s*&&\s*!gPresentedPaperStart\s*&&\s*!gPresentedPaperPause\s*&&\s*SourceCompletionEnabled\(\)',
                'exclude startup and pause screens from source completion')
        require(bridge, r'if\s*\(gPresentedPaperPause\)\s*return\s+1\s*;',
                'use the configured HUD for the complete Paper Mario pause book')
        require(bridge, r'if\s*\(gPresentedResidentTitleCard\)\s*return\s+RMGXR_MENU_PRESENTATION_OPAQUE_CARD',
                'report the opaque card to the host')
        host = (root/'Source/RMG/XR/DirectEyeFrame.inl').read_text()
        require(host, r'directMrMode\s*==\s*2\s*&&\s*sourceMode\s*!=\s*RMGXR_MENU_PRESENTATION_OPAQUE_CARD',
                'MR theater mode must preserve a recognized opaque card')
        require(host, r'presentationMode\s*==\s*RMGXR_MENU_PRESENTATION_OPAQUE_CARD\s*&&\s*FillDirectTitleBackdrop\(\)',
                'fill the two OpenXR views around the card')
        require(host, r'if\s*\(directMrMode\s*&&\s*!titleBackdrop\)',
                'MR cannot replace the already written title backdrop with the passthrough key')
    name = 'test_'+suffix
    env['RMG_XR_LEGACY_2D'] = ('0' if suffix in {
        'shared_hud_gpu', 'shared_backdrop_gpu', 'raster_menu_gpu', 'tiled_panorama_gpu'} else '1')
    exe = out/(name+'.exe')
    command = [*common,
               *(['-std=c++20', '-I'+str(root/'Source/RMG-Core')] if suffix == 'callback_logging' else []),
               str(h/(name+'.cpp')),
               *(flags if suffix in gpu else []), '-o', str(exe)]
    if suffix == 'gca_input':
        command += ['-I'+str(root/'Source'), '-I'+str(h/'stubs/gca')]
    if suffix == 'rsp_task_compat':
        command += ['-O2', '-ffunction-sections', '-fdata-sections', '-Wl,--gc-sections', '-I'+str(root/'Source/3rdParty/mupen64plus-core/src')]
    built = subprocess.run(command, env=env, capture_output=True, text=True)
    (out/(name+'.build.log')).write_bytes((built.stdout+built.stderr).encode('utf-8'))
    if built.returncode:
        print(name, 'BUILD FAILED', built.stderr, flush=True)
        results.append(dict(test=name, exit=built.returncode, stage='build'))
        (out/'latest.json').write_bytes((json.dumps(results, indent=2)+'\n').encode('utf-8'))
        if options.keep_going: continue
        raise SystemExit(built.returncode)
    extra = ['--rotation-regression'] if options.rotation_regression and suffix=='raster_menu_gpu' else []
    try:
        ran = subprocess.run([str(exe), *extra], env=env, capture_output=True, text=True, timeout=40)
    except subprocess.TimeoutExpired:
        ran = subprocess.CompletedProcess([str(exe)],124,'','Fixture exceeded 40 seconds')
    print(name, ran.returncode, ran.stdout, ran.stderr, flush=True)
    results.append(dict(test=name, exit=ran.returncode,
                        stdout=ran.stdout, stderr=ran.stderr))
    (out/'latest.json').write_bytes((json.dumps(results, indent=2)+'\n').encode('utf-8'))
    if ran.returncode and not options.keep_going:
        raise SystemExit(ran.returncode)
failed = sum(item['exit'] != 0 for item in results)
print(f'{len(results)-failed}/{len(results)} regression fixtures passed; {failed} failed.')
raise SystemExit(1 if failed else 0)
