

## Remontee des erreurs de lecture du disque

GetDiskInformation renvoie un SystemInfoResult qui contient un statut structure et un message d'erreur. RunDiagnostics ne jette plus ce statut : si la lecture du volume echoue, le message est copie dans DiagnosticReport::diskWarning et ajoute au texte du rapport. Les autres etapes continuent, ce qui permet de conserver un diagnostic partiel utile. La compilation et les essais restent reportes a la phase finale.
