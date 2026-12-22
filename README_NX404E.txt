NX404E - kit de compilation du diagnostic non intrusif

ATTENTION : ceci n'est PAS ZCarlink_NX404E_SAFE_DIAG avec projection.
Il n'installe pas de pilote et ne tente pas de projection. Compilation non verifiee sur GitHub Actions.

DEPOT : greg-gre/NX404E-WinCE
1. Ajouter nx404e_safe_diag.cpp sous src/nx404e_safe_diag.cpp
2. Ajouter build-zcarlink-safe-diag.yml sous .github/workflows/build-zcarlink-safe-diag.yml
3. Conserver build-wince.yml et src/main.cpp sans modification.
4. Actions > Build NX404E safe diagnostic (read-only) > Run workflow.
5. Si succes, telecharger NX404E-SAFE-DIAG-READONLY.
6. Verifier le format ARM/PE et les alertes de securite avant essai.
7. Executer depuis la carte SD de test via un lanceur adapte. Le programme cree NX404E_SAFE_DIAG.log dans son propre dossier.

Pour compiler la version ZCarlink avec tentative de projection, il manque les sources completes, le protocole/application Android verifies et une strategie de pilote USB reversible. Ne pas utiliser le pilote non audite sur le Clarion.
