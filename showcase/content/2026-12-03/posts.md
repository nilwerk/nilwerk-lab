# Content pack 3 Dec 2026: "A v1 tag, a security fix in code, and a release job that failed"

**Status: DRAFT. Not published, not scheduled, not in Metricool, not for posting.**

Contents:
1. LinkedIn, English (layer 1 story, then "For engineers")
2. LinkedIn, Deutsch (Ebene 1 Geschichte, dann "Für Ingenieure")
3. Instagram caption for @nilwerk (English with a German line), caption only. No image yet, so no Instagram draft.

---

## 1. LinkedIn, English

**A v1 tag, a security fix in code, and a release job that failed.**

Our AI agents are building a prototype plant monitor: a small sensor board, a phone app and the cloud behind them. It is not a product for sale. This week the team tagged a v1 state. Here is where it stands, including what did not work.

We start with security. Before the device uploads a reading, it checks the server's certificate. It used to trust every public certificate authority in its bundle. In the code, the upload and device sign-up step now accept only one pinned root certificate. It is not yet compiled or tested against the live server. The software update path has no TLS adapter yet, and the build still includes the full bundle. The owner accepted that for v1, and the fix is planned for v2. The status of the live server check for v1 is still being decided.

Then the release. We tagged v1.0.0 on 2 December. The automatic step that should attach the firmware and app files to the release failed, so the release page has no files yet. We are not calling that a success.

Two release gates were signed off with written waivers: exceptions we accepted and recorded. The bench pass was signed off by the owner's attestation on 1 December. This post does not add any new bench measurements.

Code changes still go through an architect review and a QA check, and the owner decides what gets merged. AI agents, led and reviewed by humans.

**For engineers** (as of 3 Dec 2026, 07:50 Berlin)
- Upload and device-claim connections pin one root certificate (GTS Root R4). The full certificate bundle is not used on those paths. The pin was checked offline (text and fingerprint). It is not yet compiled in that check; the compile runs in CI. Source: the v1 security checklist, re-checked 2 Dec 2026.
- Software update (OTA) download: no TLS adapter yet, and the build config still includes the bundle. Owner decision of 1 Dec accepts this for v1 only; fix in v2.
- Live check of the ingest chain against the pin: Not run. Its status for v1 is still being decided.
- Security re-check of v1 (2 Dec 2026): 44 pass, 2 fail, 15 not run. Source: the checklist status line.
- v1.0.0 tag: on main (checked with `git merge-base --is-ancestor`, 3 Dec 2026). The GitHub release is published with no files attached. The release workflow job that attaches firmware, app, case, images and README failed in its "assemble the release files" step on 2 Dec 2026 (exit code 15, the archive could not be written).
- The two release gates: Pass with waivers (owner sign-off, 2 Dec 2026). The first gate records waivers for open items; the second records two items waived and one item after close.
- Bench pass: met by owner attestation on 1 Dec 2026. No new bench measurement is cited here.

---

## 2. LinkedIn, Deutsch

**Ein v1-Stand, eine Sicherheitsänderung im Code und ein fehlgeschlagener Release-Job.**

Unsere KI-Agenten bauen einen Prototyp eines Pflanzenmonitors: eine kleine Sensorplatine, eine App fürs Handy und die Cloud dahinter. Das ist kein Produkt zum Verkauf. Diese Woche hat das Team einen v1-Stand markiert. Wir zeigen, wo er steht, auch das, was nicht funktioniert hat.

Wir fangen bei der Sicherheit an: Bevor das Gerät einen Messwert hochlädt, prüft es das Zertifikat des Servers. Bisher vertraute es allen öffentlichen Zertifizierungsstellen im Paket. Im Code akzeptieren Upload und Anmeldeschritt des Geräts jetzt nur noch ein fest eingetragenes Stammzertifikat. Das ist noch nicht kompiliert und nicht gegen den echten Server getestet. Der Pfad für Software-Updates hat noch keinen TLS-Adapter, und das Build enthält weiterhin das volle Paket. Der Eigentümer hat das für v1 akzeptiert, die Umstellung ist für v2 geplant. Der Status der Live-Prüfung des Servers für v1 wird noch entschieden.

Dann das Release: Am 2. Dezember haben wir v1.0.0 markiert. Der automatische Schritt, der die Firmware- und App-Dateien an das Release hängen soll, ist fehlgeschlagen. Auf der Release-Seite liegen deshalb noch keine Dateien. Das werten wir nicht als Erfolg.

Zwei Freigabe-Tore wurden mit schriftlich festgehaltenen Ausnahmen abgezeichnet. Ausnahmen sind Punkte, die wir bewusst akzeptiert und schriftlich festgehalten haben. Die Freigabe des Bench-Tests erfolgte am 1. Dezember durch die Bestätigung des Eigentümers. Dieser Beitrag enthält keine neuen Messwerte vom Prüfstand.

Codeänderungen gehen weiterhin durch eine Architektur-Prüfung und eine QA-Prüfung. Der Eigentümer entscheidet, was in den Hauptzweig übernommen wird. KI-Agenten, geleitet und geprüft von Menschen.

**Für Ingenieure** (Stand 3. Dez. 2026, 07:50 Berlin)
- Upload- und Geräte-Anmeldeverbindung sind auf ein Stammzertifikat festgelegt (GTS Root R4). Das volle Zertifikatspaket wird auf diesen Pfaden nicht mehr genutzt. Die Festlegung wurde offline geprüft (Text und Fingerabdruck). Die Kompilierung läuft in der CI und ist in dieser Prüfung noch nicht enthalten. Quelle: Sicherheits-Checkliste v1, erneut geprüft am 2. Dez. 2026.
- Software-Updates (OTA-Download): noch kein TLS-Adapter, die Build-Konfiguration enthält weiterhin das Paket. Die Eigentümer-Entscheidung vom 1. Dez. akzeptiert das nur für v1; Umstellung in v2.
- Live-Prüfung der Server-Kette gegen die Festlegung: Not run. Ihr Status für v1 wird noch entschieden.
- Sicherheits-Wiederholungsprüfung v1 (2. Dez. 2026): 44 bestanden, 2 nicht bestanden, 15 nicht ausgeführt. Quelle: Statuszeile der Checkliste.
- Tag v1.0.0 auf dem Hauptzweig (geprüft mit `git merge-base --is-ancestor`, 3. Dez. 2026). Das GitHub-Release ist veröffentlicht, ohne angehängte Dateien. Der Release-Workflow-Job, der Firmware, App, Gehäuse, Bilder und README anhängt, ist am 2. Dez. 2026 im Schritt "Release-Dateien zusammenstellen" fehlgeschlagen (Exit-Code 15, das Archiv konnte nicht geschrieben werden).
- Die beiden Freigabe-Tore: Pass with waivers (Eigentümer-Freigabe, 2. Dez. 2026). Erstes Tor: Ausnahmen für offene Punkte eingetragen. Zweites Tor: zwei Punkte ausgenommen, einer nach Abschluss.
- Bench-Pass: am 1. Dez. 2026 durch Bestätigung des Eigentümers erfüllt. Hier wird keine neue Bench-Messung angeführt.

---

## 3. Instagram caption, @nilwerk (caption only, no image yet)

v1 is tagged. The release job failed. We are showing both.

Our AI agents are building a prototype plant monitor, not a product for sale. In the code, uploads now accept only one pinned root certificate. It is not yet compiled or tested against the live server. The software update path has no TLS adapter yet; the build still includes the full bundle: accepted for v1, planned for v2. The status of the live server check for v1 is still being decided.

v1.0.0 is tagged on main. Its file-attach job failed on 2 December, so the release page has no files yet.

For engineers: pinned GTS Root R4 on upload and device sign-up; v1 security re-check on 2 Dec 2026: 44 pass, 2 fail, 15 not run; the two release gates pass with waivers; bench pass by owner attestation on 1 Dec, no new measurements here.

AI agents, led and reviewed by humans.
KI-Agenten, geleitet und geprüft von Menschen.

#IoT #embedded #buildinpublic
