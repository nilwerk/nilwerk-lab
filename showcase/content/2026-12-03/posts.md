# Content pack 3 Dec 2026: "A v1 tag, a security fix in code, and a release job that failed"

**Status: DRAFT. Not published, not scheduled, not in Metricool, not for posting.**
Before any of these posts goes out: a Needs Arsany row (type *Post approval*, proposed text in the PR), a technical check by the architect review, a native German check for the German text, and a recount on the posting day. Every state claim below is dated "as of 3 Dec 2026, 07:50 Berlin" and must be re-read that day. Source for each claim: `claim-check.md` in this folder.

**Image status: none.** No real image exists for this pack. The Instagram caption is drafted, but no Instagram draft is created until a real capture exists (Instagram rejects a text-only post). Nothing here is a mock-up. A real capture of the release page would show the missing files, which is the honest picture.

Contents:
1. LinkedIn, English (layer 1 story, then "For engineers")
2. LinkedIn, Deutsch (Ebene 1 Geschichte, dann "Für Ingenieure")
3. Instagram caption for @nilwerk (English with a German line), caption only

Public text carries no PR numbers, no task IDs, no decision IDs, no first names, no file paths and no prices. Commit IDs, run IDs and file paths appear only in `claim-check.md`, which is for reviewers.

---

## 1. LinkedIn, English

**A v1 tag, a security fix in code, and a release job that failed.**

Our AI agents are building a prototype plant monitor: a small sensor board, a phone app and the cloud behind them. It is not a product for sale. This week the team tagged a v1 state. Here is where it stands, including what did not work.

Security first. Before the device uploads a reading, it checks the server's certificate. It used to trust every public certificate authority in its bundle. Now the upload and the device sign-up step trust one pinned root certificate only. The owner has confirmed this gap is closed in code. The software update path is not covered yet: it still uses the bundle. The owner accepted that for v1, and it is planned for v2. A live check that the real server presents the pinned chain has not run yet. It is a gate for v1.

Then the release. We tagged v1.0.0 on 2 December. The automatic step that should attach the firmware and app files to the release failed, so the release page has no files yet. We are not calling that a success.

Two quality gates passed, each with written waivers: exceptions we accepted and recorded. The bench pass was signed off by the owner's attestation on 1 December. This post does not add any new bench measurements.

Code changes still go through an architect review and a QA check, and the owner decides what gets merged. AI agents, led and reviewed by humans.

**For engineers** (as of 3 Dec 2026, 07:50 Berlin)
- Upload and device-claim connections pin one root certificate (GTS Root R4). The full certificate bundle is not used on those paths. The pin was checked offline (text and fingerprint). It is not yet compiled in that check; the compile runs in CI. Source: the v1 security checklist, re-checked 2 Dec 2026.
- Software update (OTA) download: no TLS adapter yet, and the build config still includes the bundle. Owner decision of 1 Dec accepts this for v1 only; fix in v2.
- Live check of the ingest chain against the pin: Not run. Owner decision of 2 Dec makes it a v1 gate, to run read-only on the release build.
- Security re-check of v1 (2 Dec 2026): 44 pass, 2 fail, 15 not run. Source: the checklist status line.
- v1.0.0 tag: on main (checked with `git merge-base --is-ancestor`, 3 Dec 2026). The GitHub release is published with no files attached. The release workflow job that attaches firmware, app, case, images and README failed in its "assemble the release files" step on 2 Dec 2026 (exit code 15, the archive could not be written).
- Quality gates G5 and G6: Pass with waivers (owner decision, 2 Dec 2026). G5: two waivers. G6: two items waived, one item after close.
- Bench pass: met by owner attestation on 1 Dec 2026. No new bench measurement is cited here.

---

## 2. LinkedIn, Deutsch

**Ein v1-Stand, eine Sicherheitsänderung im Code und ein fehlgeschlagener Release-Job.**

Unsere KI-Agenten bauen einen Prototyp eines Pflanzenmonitors: eine kleine Sensorplatine, eine App fürs Handy und die Cloud dahinter. Das ist kein Produkt zum Verkauf. Diese Woche hat das Team einen v1-Stand markiert. Wir zeigen, wo er steht, auch das, was nicht funktioniert hat.

Zuerst zur Sicherheit: Bevor das Gerät einen Messwert hochlädt, prüft es das Zertifikat des Servers. Bisher vertraute es allen öffentlichen Zertifizierungsstellen in seinem Paket. Jetzt akzeptieren der Upload und der Anmeldeschritt des Geräts nur noch ein fest eingetragenes Stammzertifikat. Der Eigentümer hat bestätigt, dass diese Lücke im Code geschlossen ist. Der Pfad für Software-Updates ist noch nicht umgestellt und nutzt weiterhin das Paket. Der Eigentümer hat das für v1 akzeptiert, die Umstellung ist für v2 geplant. Eine Live-Prüfung, dass der echte Server diese Kette vorlegt, ist noch nicht gelaufen. Sie ist ein Tor für v1.

Dann das Release: Am 2. Dezember haben wir v1.0.0 markiert. Der automatische Schritt, der die Firmware- und App-Dateien an das Release hängen soll, ist fehlgeschlagen. Auf der Release-Seite liegen deshalb noch keine Dateien. Das werten wir nicht als Erfolg.

Zwei Qualitätstore wurden mit dokumentierten Ausnahmen bestanden. Ausnahmen sind Punkte, die wir bewusst akzeptiert und schriftlich festgehalten haben. Die Freigabe des Bench-Tests erfolgte am 1. Dezember durch die Bestätigung des Eigentümers. Dieser Beitrag enthält keine neuen Messwerte vom Prüfstand.

Codeänderungen gehen weiterhin durch eine Architektur-Prüfung und eine QA-Prüfung. Der Eigentümer entscheidet, was in den Hauptzweig übernommen wird. KI-Agenten, geleitet und geprüft von Menschen.

**Für Ingenieure** (Stand 3. Dez. 2026, 07:50 Berlin)
- Upload- und Geräte-Anmeldeverbindung sind auf ein Stammzertifikat festgelegt (GTS Root R4). Das volle Zertifikatspaket wird auf diesen Pfaden nicht mehr genutzt. Die Festlegung wurde offline geprüft (Text und Fingerabdruck). Die Kompilierung läuft in der CI und ist in dieser Prüfung noch nicht enthalten. Quelle: Sicherheits-Checkliste v1, erneut geprüft am 2. Dez. 2026.
- Software-Updates (OTA-Download): noch kein TLS-Adapter, die Build-Konfiguration enthält weiterhin das Paket. Die Eigentümer-Entscheidung vom 1. Dez. akzeptiert das nur für v1; Umstellung in v2.
- Live-Prüfung der Server-Kette gegen die Festlegung: Not run. Die Eigentümer-Entscheidung vom 2. Dez. macht sie zu einem Tor für v1, schreibgeschützt auf dem Release-Build.
- Sicherheits-Wiederholungsprüfung v1 (2. Dez. 2026): 44 bestanden, 2 nicht bestanden, 15 nicht ausgeführt. Quelle: Statuszeile der Checkliste.
- Tag v1.0.0 auf dem Hauptzweig (geprüft mit `git merge-base --is-ancestor`, 3. Dez. 2026). Das GitHub-Release ist veröffentlicht, ohne angehängte Dateien. Der Release-Workflow-Job, der Firmware, App, Gehäuse, Bilder und README anhängt, ist am 2. Dez. 2026 im Schritt "Release-Dateien zusammenstellen" fehlgeschlagen (Exit-Code 15, das Archiv konnte nicht geschrieben werden).
- Qualitätstore G5 und G6: Pass with waivers (Eigentümer-Entscheidung, 2. Dez. 2026). G5: zwei Ausnahmen. G6: zwei Punkte ausgenommen, einer nach Abschluss.
- Bench-Pass: am 1. Dez. 2026 durch Bestätigung des Eigentümers erfüllt. Hier wird keine neue Bench-Messung angeführt.

*Note for the German check: the English status words "Pass with waivers" and "Not run" are kept as the gate labels used in the project records. A native speaker decides whether to translate them (for example "Bestanden mit Ausnahmen", "Nicht ausgeführt") before posting.*

---

## 3. Instagram caption, @nilwerk (caption only, no image yet)

**Image: none yet. No Instagram draft until a real capture exists.**

v1 is tagged. The release job failed. We are showing both.

Our AI agents are building a prototype plant monitor, not a product for sale. The device now checks the server certificate against one pinned root for uploads. The software update path still uses the full bundle: accepted for v1, planned for v2. The live server check has not run yet.

v1.0.0 is tagged on main. Its file-attach job failed on 2 December, so the release page has no files yet.

For engineers: pinned GTS Root R4 on upload and device sign-up; v1 security re-check on 2 Dec 2026: 44 pass, 2 fail, 15 not run; quality gates G5 and G6 pass with waivers; bench pass by owner attestation on 1 Dec, no new measurements here.

AI agents, led and reviewed by humans.
KI-Agenten, geleitet und geprüft von Menschen.

#IoT #embedded #buildinpublic
