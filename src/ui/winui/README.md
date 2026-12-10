

## Remontee des erreurs de lecture disque

Le service de diagnostic verifie maintenant le statut structure renvoye par GetDiskInformation. Si le volume Windows ne peut pas etre interroge, son message est conserve dans DiagnosticReport::diskWarning et affiche comme avertissement dans le rapport. Les autres scanners continuent afin de fournir les informations encore accessibles. Ce controle a ete relu statiquement ; aucune compilation n'a ete lancee avant la phase finale.
