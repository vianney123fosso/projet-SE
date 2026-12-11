---
name: decision
description: Instruire une décision de modélisation (options, conséquences sur le modèle et côté SE) avant que Vianney tranche.
disable-model-invocation: true
argument-hint: "[question ou point du journal]"
---

Instruire la décision : $ARGUMENTS

1. Relis les décisions en vigueur de `journal.md` qui contraignent la question.
2. Présente 2 à 4 options réalistes. Pour chacune :
   - conséquences sur le modèle (hypothèses, propriétés, validation) ;
   - conséquences côté SE (ressources, synchronisation, problème classique) ;
   - coût en code ;
   - sources qui la soutiennent (seulement des sources vérifiées, sinon le dire).
3. Donne ton avis à part, signalé comme tel.
4. Attends la réponse de Vianney. Ensuite seulement, propose la ligne du tableau de
   `journal.md` (numéro suivant, date, sa justification dans ses mots, statut) et, si
   elle remplace une décision, la mise à jour du statut de l'ancienne. N'écris dans
   `journal.md` qu'après son accord sur le texte.
