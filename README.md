

La navigation WinUI utilise maintenant le contrat C++ type
`src/ui/winui/NavigationSection.h`. Les identifiants de destinations sont
convertis en enum avant l'affichage du contenu ; une destination inconnue est
signalee explicitement. Cela prepare la separation entre navigation, pages et
services applicatifs.


Le contenu descriptif des sections WinUI est maintenant centralise dans
`src/ui/winui/NavigationContent.h`. Le code de la fenetre se concentre sur la
navigation et l'affichage, sans melanger les libelles de chaque section a la
logique de presentation. Les services metier ne sont pas encore connectes a
cette interface.
