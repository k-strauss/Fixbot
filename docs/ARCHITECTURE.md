

## Phase 4 - projet hote WinUI et compilation CI

Une premiere cible WinUI 3 C++/WinRT distincte de l'application Win32 est
ajoutee dans `src/ui/winui/FixBot.WinUI.vcxproj`. Elle utilise MSBuild,
Windows App SDK 2.7.0 et Microsoft.Windows.CppWinRT 2.0.250303.1, avec un
SDK Windows 10.0.26100.0 et une version minimale declaree 10.0.19041.0.
Le point d'entree WinUI est `main.cpp`. Le projet est configure en mode
non empaquete pour ce premier essai.

Le workflow `.github/workflows/windows-build.yml` installe MSBuild, conserve
la compilation CMake Win32 et ajoute la restauration/compilation de la cible
WinUI. Il verifie la presence des deux executables avant de publier l'artefact.

Les pages WinUI sont encore provisoires et ne sont pas connectees aux services
C++ du coeur. Un build CI reussi est necessaire avant de considerer la cible
compilee ; des tests de lancement, dependances runtime et compatibilite Windows
10/11 restent indispensables. L'ancienne cible Win32 reste intacte.
