"""Qt fixture: real SettingsDialog.ui plus extracted production VR methods.
Core persistence and XR submission are mocked; no game/headset claim.
"""
from pathlib import Path
import re,subprocess,sys
h=Path(__file__).resolve().parent;root=h.parents[1];out=h/'results';out.mkdir(exist_ok=True)
sys.path.insert(0, str(root/'Tests/UI'))
from fixture_tools import compile_test, qt_flags, qt_tool, run_fixture

source=root/'Source/RMG/UserInterface/Dialog/SettingsDialog.cpp'
s=source.read_text(encoding='utf-8')
methods=['setupVRResolution','setupStereoWindow','previewStereoWindow','setupMixedReality','syncQuestSizing','setupVRNumericControls','setupStandaloneSbs','previewStandaloneSbs','setupDesktopDisplay','syncBackgroundAspect','on_xrBackgroundLockAspectCheckBox_toggled','on_xrBackgroundHeightSlider_valueChanged','on_xrBackgroundCopiesSlider_valueChanged','on_xrBackgroundParallaxSlider_valueChanged','on_xrHudResetButton_clicked','on_xrBackgroundResetButton_clicked','previewXrBackground','on_xrBackgroundGroupBox_toggled','on_xrBackgroundSizeSlider_valueChanged','on_xrBackgroundPlacementComboBox_currentIndexChanged','on_xrBackgroundOffsetXSlider_valueChanged','on_xrBackgroundOffsetYSlider_valueChanged','on_xrBackgroundDistanceSlider_valueChanged','xrFloat','xrInt','writeVRValues','saveCurrentVRToGame','canPreviewVR','isRunningVRProfileGame','updateVRProfileControls','ShowGameVRTab','previewXrWorld','on_xrWorldSizeSlider_valueChanged','on_xrWorldXSlider_valueChanged','on_xrWorldYSlider_valueChanged','on_xrWorldDepthSlider_valueChanged','on_xrWorldResetButton_clicked','~SettingsDialog','ShowVRTab','currentIndex','previewXrHud','loadVRSettings','loadDefaultVRSettings','saveVRSettings','on_xrModeComboBox_currentIndexChanged','on_xrHudPlacementComboBox_currentIndexChanged','on_xrHudSizeSlider_valueChanged','on_xrHudDistanceSlider_valueChanged','on_xrHudOffsetXSlider_valueChanged','on_xrHudOffsetYSlider_valueChanged']
methods.extend(['ShowShaderHunter', 'resetVrSceneLayers'])
chunks=[re.search(r'enum class SettingsDialogTab\s*\{.*?\};',s,re.S).group()]
for name in methods:
 matches=list(re.finditer(r'(?:void|int|float|bool)?\s*SettingsDialog::'+re.escape(name)+r'\([^)]*\)(?:\s+const)?\s*\{',s))
 if not matches: raise RuntimeError("Missing SettingsDialog method: "+name)
 for m in matches:
  a=m.start();b=m.end();depth=1
  while depth:
   depth+=(s[b]=='{')-(s[b]=='}');b+=1
  chunks.append(s[a:b])
(out/'vr_methods.inl').write_text('\n'.join(chunks), encoding='utf-8')
a=s.index('    auto* hunterPage =');b=s.index('    auto* troubleshooting =',a)
(out/'vr_hunter_page.inl').write_text(s[a:b], encoding='utf-8')
a=s.index('    auto* resetAll =');b=s.index('    setupDesktopDisplay();',a)
(out/'vr_reset_button.inl').write_text(s[a:b], encoding='utf-8')
main=(root/'Source/RMG/UserInterface/MainWindow.cpp').read_text(encoding='utf-8')
a=main.index('void MainWindow::openSettings(');b=main.index('\nvoid MainWindow::on_Action_View_Toolbar',a)
(out/'vr_open_settings.inl').write_text(main[a:b], encoding='utf-8')
subprocess.run([qt_tool('uic'),source.with_suffix('.ui'),'-o',out/'ui_VRFixture.h'],check=True,timeout=30)
subprocess.run([qt_tool('moc'),'-DRMG_XR',h/'test_vr_settings.cpp','-o',out/'test_vr_settings.moc'],check=True,timeout=30)
key=root/'Source/RMG/UserInterface/Widget/KeybindButton'
subprocess.run([qt_tool('moc'),key.with_suffix('.hpp'),'-o',out/'moc_vr_keybind.cpp'],check=True,timeout=30)
exe=out/'test_vr_settings.exe'
compile_test('-std=c++17','-O2','-DRMG_XR','-I'+str(root/'Source'),'-I'+str(root/'Source/RMG'),
             '-I'+str(out), h/'test_vr_settings.cpp', key.with_suffix('.cpp'),
             out/'moc_vr_keybind.cpp', *qt_flags(), '-o',exe)
run_fixture(exe,extra_env={'RMG_XR_DIRECT_EYES':'1'})
