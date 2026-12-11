# Hardware

KiCad-projektet för Vedtimer-kortet.

Lägg här:

- `*.kicad_pro`, `*.kicad_sch`, `*.kicad_pcb`: själva projektet
- egna symbol- och fotavtrycksbibliotek som projektet använder (`*.kicad_sym`, `*.pretty/`)
- `production/`: Gerber, borrfiler, BOM och placeringsfil (CPL) för varje beställning, gärna i en undermapp per revision, till exempel `production/rev_c/`

KiCads backupfiler, låsfiler och cachefiler hålls utanför Git av `.gitignore` i roten. Gamla versioner behöver inga egna kopior, eftersom de finns i Git-historiken.
