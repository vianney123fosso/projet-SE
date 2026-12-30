#!/bin/bash
# Consommateur de test : ne consomme plus après 10 observations (fenêtre en pause).
exec "${BIN:-.}/obs_dump" --pause-apres 10 "$@"
