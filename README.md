

## Fiabilite du diagnostic disque

Le service de diagnostic conserve maintenant le message d'erreur renvoye par la lecture du volume Windows. Si cette lecture echoue, le rapport presente un avertissement distinct au lieu de masquer l'echec derriere un rapport disque vide ou ambigu. Les autres etapes du diagnostic continuent. Le point d'entree WinUI inclut aussi explicitement les declarations Windows necessaires a sa boite de dialogue d'erreur. Aucun build n'a ete lance ; la compilation reste reservee a la phase finale.
