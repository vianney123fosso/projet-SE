#!/bin/bash
# Consommateur de test : 50 ms après chaque observation lue.
exec "${BIN:-.}/obs_dump" --lent "$@"
