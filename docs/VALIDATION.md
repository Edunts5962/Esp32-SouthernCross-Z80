# Validation / Validation

- Eight focused host cases passed: web polling, visual/assembler diagnostics, SD workspace, HTTP gzip, each with Wi-Fi build enabled and disabled; mocked peripherals and synthetic credentials only. These tests were run before the last cosmetic title-only change.
- The original monitor regression executable passes the complete matrix/relay scenario for SCM 1.5 and 1.8. The same test fails its matrix-lit assertion with SCM 1.21, 1.4, 1.6 and 1.7 in both the source archive and public archive. No fix is included; CPU core and ROM bytes are unchanged.
- Target ESP32-S3 compilation and real-hardware revalidation of this public package have not been performed. The source archive was hardware-validated by its user; this package has different photo assets and public SD names.
- Web and TFT artwork is deliberately limited to neutral placeholders/functional drawings where redistribution permission for historical photographs is unconfirmed.
- The public SD program catalogue was rebuilt after neutral file renames and comment-only edits. A fresh SD payload is recommended.

FR : Les essais hôte ciblés sont réussis ; le test ancien de matrice présente les mêmes échecs sur certaines ROM que l'archive source. La compilation et la recette matérielle du paquet public restent à faire. Les photos à droits incertains ne sont pas distribuées.
