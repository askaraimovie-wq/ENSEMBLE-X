====================================================================
  ENSEMBLE X v1.0.0  |  Noise Mu6ix Studio (N6)
  Windows VST3 - GitHub Actions Cloud Build & Test Guide
====================================================================

1. இந்த ZIP ஃபைலில் உள்ள 9 ஃபைல்களும் 100% Flat (சப்-ஃபோல்டர் இல்லாமல்) உள்ளன:
   - CMakeLists.txt
   - EnsembleThemes.h
   - EnsembleEngine.h
   - PluginProcessor.h
   - PluginProcessor.cpp
   - PluginEditor.h
   - PluginEditor.cpp
   - build.yml
   - README_SETUP_TAMIL.txt

2. GitHub-ல் அப்லோட் செய்து VST3 எடுப்பது எப்படி? (3 எளிய படிகள்):
   படி 1: GitHub-ல் புது Repository உருவாக்குங்கள் (எ.கா. ENSEMBLE-X).
   படி 2: ZIP-ஐ Extract செய்து, 'build.yml' தவிர மற்ற ஃபைல்கள் அனைத்தையும்
          நேரடியாக Repository-யின் Root-ல் Upload செய்யுங்கள்.
   படி 3: GitHub-ல் "Add file -> Create new file" கிளிக் செய்து,
          ஃபைல் பெயரை  .github/workflows/build.yml  என்று டைப் செய்து,
          அதில் இந்த ZIP-ல் உள்ள build.yml உள்ளடக்கத்தை Copy-Paste செய்து
          Commit பண்ணுங்கள்.
   படி 4: மேலே உள்ள "Actions" டேப் சென்றால் 3-5 நிமிடங்களில் பச்சை நிற
          டிக் வந்து, கீழே "ENSEMBLE_X_v1.0.0_Windows_VST3" என்ற ZIP
          Artifact கிடைக்கும். அதை டவுன்லோட் செய்து:
          C:\Program Files\Common Files\VST3\
          ஃபோல்டரில் போட்டு FL Studio-வில் Scan பண்ணுங்கள்!

3. உங்கள் சாம்பிள் ஃபோல்டர்களை இணைப்பது எப்படி?
   - பிளகினில் மேலே உள்ள "SOURCE" டேப் செல்லுங்கள்.
   - நேரடியாக 4 ஃபோல்டர்களைத் தேர்வு செய்யலாம்:
       1. PICK BIG FOLDER
       2. PICK MEDIUM FOLDER
       3. PICK SMALL FOLDER
       4. PICK HIGH / HAT FOLDER
   - அல்லது ஒரே ஒரு Master Library ஃபோல்டருக்குள்
     TAIKO / WORLD / DRAMA / FOLK -> Big / Medium / Small / High
     என்று வைத்து "SELECT ROOT LIBRARY FOLDER" கொடுக்கலாம்.
   - நீங்கள் ஒருமுறை செலக்ட் செய்த ஃபோல்டர் தானாக சேவ் ஆகிவிடும்!
   - ஃபோல்டர் செட் செய்வதற்கு முன்பே Built-in Demo Test Sounds மூலம்
     எல்லா பட்டன்களையும் உடனே டெஸ்ட் செய்து பார்க்கலாம்.

4. எதிர்கால Commercial Release-க்கு SOURCE பக்கத்தை மறைப்பது எப்படி?
   - build.yml-ல் உள்ள -DENSEMBLE_CREATOR_MODE=ON என்பதை
     -DENSEMBLE_CREATOR_MODE=OFF என்று மாற்றினால் போதும்!
     SOURCE பக்கம் முழுமையாக மறைந்துவிடும்.
