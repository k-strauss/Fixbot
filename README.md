

### Phase 4 - premier projet hote WinUI 3

La migration dispose maintenant d'un projet MSBuild C++/WinRT distinct :
- `src/ui/winui/FixBot.WinUI.vcxproj` configure une cible Windows x64 non empaquetee ;
- `src/ui/winui/main.cpp` fournit le point d'entree WinUI ;
- les versions NuGet sont epinglees : Windows App SDK 2.7.0 et
  Microsoft.Windows.CppWinRT 2.0.250303.1 ;
- le SDK Windows de compilation est 10.0.26100.0 et la version minimale
  declaree est Windows 10 10.0.19041.0 ;
- le workflow GitHub Actions restaure et compile desormais la cible Win32
  historique et la cible WinUI 3, puis verifie la presence des deux executables.

La fenetre WinUI propose toujours quatre destinations provisoires ; les pages
ne sont pas encore connectees aux services de diagnostic et de reparation.
La cible Win32 n'a pas ete retiree. La compilation WinUI doit maintenant etre
confirmee par la CI ; les essais de lancement et de compatibilite Windows 10/11
restent a faire.
