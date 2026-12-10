

### Regle de compilation pendant le developpement

Les compilations automatiques sont suspendues pendant les phases de
construction. Le workflow `.github/workflows/windows-build.yml` est maintenant
manuel uniquement. La compilation complete des deux interfaces (Win32 et
WinUI 3), la verification des executables et la publication de l'artefact
seront effectuees une seule fois apres toutes les phases, pendant la phase
finale. Les erreurs relevees lors du dernier essai WinUI restent a corriger
avant cette validation finale.

### Etat de la migration WinUI 3

Le projet hote C++/WinRT, la fenetre XAML et les quatre destinations de
navigation sont en place. Les destinations affichent encore du contenu
provisoire : la connexion aux services du coeur, les pages completes et les
essais de lancement restent a realiser. La version Win32 historique est
conservee comme solution de repli.
