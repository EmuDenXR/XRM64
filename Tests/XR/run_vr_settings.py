"""Qt fixture: real SettingsDialog.ui plus extracted production VR methods.
Core persistence and XR submission are mocked; no game/headset claim.
"""
from pathlib import Path
import os,re,shlex,shutil,subprocess
h=Path(__file__).resolve().parent;root=h.parents[1];out=h/'results';out.mkdir(exist_ok=True)
prefix=Path(shutil.which('g++')).parent.parent
qt=prefix/'share/qt6/bin'
source=root/'Source/RMG/UserInterface/Dialog/SettingsDialog.cpp'
s=source.read_text()
methods=['setupVRResolution','setupStereoWindow','previewStereoWindow','setupMixedReality','syncQuestSizing','setupVRNumericControls','setupStandaloneSbs','previewStandaloneSbs','setupDesktopDisplay','syncBackgroundAspect','on_xrBackgroundLockAspectCheckBox_toggled','on_xrBackgroundHeightSlider_valueChanged','on_xrBackgroundCopiesSlider_valueChanged','on_xrBackgroundParallaxSlider_valueChanged','on_xrHudResetButton_clicked','on_xrBackgroundResetButton_clicked','previewXrBackground','on_xrBackgroundGroupBox_toggled','on_xrBackgroundSizeSlider_valueChanged','on_xrBackgroundPlacementComboBox_currentIndexChanged','on_xrBackgroundOffsetXSlider_valueChanged','on_xrBackgroundOffsetYSlider_valueChanged','on_xrBackgroundDistanceSlider_valueChanged','xrFloat','xrInt','writeVRValues','saveCurrentVRToGame','canPreviewVR','isRunningVRProfileGame','updateVRProfileControls','ShowGameVRTab','previewXrWorld','on_xrWorldSizeSlider_valueChanged','on_xrWorldXSlider_valueChanged','on_xrWorldYSlider_valueChanged','on_xrWorldDepthSlider_valueChanged','on_xrWorldResetButton_clicked','~SettingsDialog','ShowVRTab','currentIndex','previewXrHud','loadVRSettings','loadDefaultVRSettings','saveVRSettings','on_xrModeComboBox_currentIndexChanged','on_xrHudPlacementComboBox_currentIndexChanged','on_xrHudSizeSlider_valueChanged','on_xrHudDistanceSlider_valueChanged','on_xrHudOffsetXSlider_valueChanged','on_xrHudOffsetYSlider_valueChanged']
methods.extend(['ShowShaderHunter', 'resetVrSceneLayers'])
chunks=[re.search(r'enum class SettingsDialogTab\s*\{.*?\};',s,re.S).group()]
for name in methods:
 matches=list(re.finditer(r'(?:void|int|float|bool)?\s*SettingsDialog::'+re.escape(name)+r'\([^)]*\)(?:\s+const)?\s*\{',s))
 assert matches,name
 for m in matches:
  a=m.start();b=m.end();depth=1
  while depth:
   depth+=(s[b]=='{')-(s[b]=='}');b+=1
  chunks.append(s[a:b])
(out/'vr_methods.inl').write_text('\n'.join(chunks))
a=s.index('    auto* hunterPage =');b=s.index('    auto* troubleshooting =',a)
(out/'vr_hunter_page.inl').write_text(s[a:b])
a=s.index('    auto* resetAll =');b=s.index('    setupDesktopDisplay();',a)
(out/'vr_reset_button.inl').write_text(s[a:b])
main=(root/'Source/RMG/UserInterface/MainWindow.cpp').read_text()
a=main.index('void MainWindow::openSettings(');b=main.index('\nvoid MainWindow::on_Action_View_Toolbar',a)
(out/'vr_open_settings.inl').write_text(main[a:b])
subprocess.run([str(qt/'uic.exe'),str(root/'Source/RMG/UserInterface/Dialog/SettingsDialog.ui'),'-o',str(out/'ui_VRFixture.h')],check=True)
subprocess.run([str(qt/'moc.exe'),'-DRMG_XR',str(h/'test_vr_settings.cpp'),'-o',str(out/'test_vr_settings.moc')],check=True)
key=root/'Source/RMG/UserInterface/Widget/KeybindButton'
subprocess.run([str(qt/'moc.exe'),str(key.with_suffix('.hpp')),'-o',str(out/'moc_vr_keybind.cpp')],check=True)
flags=shlex.split(subprocess.check_output(['pkg-config','--cflags','--libs','Qt6Widgets'],text=True));flags=[x.replace('/C/','C:/').replace('/c/','C:/') for x in flags]
exe=out/'test_vr_settings.exe'
subprocess.run(['g++','-std=c++17','-O2','-DRMG_XR','-I'+str(root/'Source'),'-I'+str(root/'Source/RMG'),'-I'+str(out),str(h/'test_vr_settings.cpp'),str(key.with_suffix('.cpp')),str(out/'moc_vr_keybind.cpp'),*flags,'-o',str(exe)],check=True)
subprocess.run([str(exe)],env=dict(os.environ,QT_QPA_PLATFORM='offscreen',RMG_XR_DIRECT_EYES='1'),check=True,timeout=20)
