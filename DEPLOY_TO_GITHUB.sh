#!/bin/bash
set -e
echo ">>> Packar upp och tvingar upp KOLOSS till ditt GitHub-repo..."
git init
git checkout -B main
git add .
git commit -m "Deploy complete KOLOSS Dual-Loop Euclidean VST3"
git remote remove origin 2>/dev/null || true
git remote add origin https://github.com/phunkshunz/koloss-VSTi.git
git push -u origin main --force
echo ">>> KLART! Gå in på https://github.com/phunkshunz/koloss-VSTi/actions så ser du VST3-bygget snurra!"
