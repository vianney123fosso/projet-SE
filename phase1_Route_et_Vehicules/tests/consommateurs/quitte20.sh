#!/bin/bash
# Consommateur de test : se termine après 20 observations (fenêtre fermée).
exec "${BIN:-.}/obs_dump" --quitter-apres 20 "$@"
