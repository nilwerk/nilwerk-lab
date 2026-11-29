// User-facing text for a failed or incomplete export (A-107, NFR-07). Honest about what happened: when the photos fail NOTHING is handed over (no file is saved on the device) and delete stays locked.
// The screen passes its own catalogue keys (generic error, ready line) so the string test can see them.
import { t } from '../i18n';
import { PlantsError, type ExportResult } from '../plants/types';

/** detailed: the account flow keeps the photo-specific copy (which says delete stays locked). The plant flow passes false and gets the generic line, since its delete is no longer gated on export (owner decision 28 Nov). */
export function exportErrorText(e: unknown, genericKey: string, detailed = true): string {
  if (detailed && e instanceof PlantsError) {
    if (e.code === 'photos_expired') return t('export.photos.expired');
    if (e.code === 'photos_rejected') return t('export.photos.rejected');
    if (e.code === 'photos_none') return t('export.photos.none');
    if (e.code === 'photos_too_large') return t('export.photos.tooLarge');
    if (e.code === 'photos_archive') return t('export.photos.archive');
    if (e.code === 'photos_failed') return e.total ? t('export.photos.failed', { failed: e.failed ?? 0, total: e.total }) : t('export.photos.noList');
  }
  return t(genericKey);
}

/** The info line after a finished export. An incomplete one (CSV) says so with csvKey (the account flow says delete stays locked; the plant flow does not). */
export function exportDoneText(r: ExportResult, readyKey: string, csvKey = 'export.csvIncomplete'): string {
  if (!r.complete) return t(csvKey, { fileName: r.fileName });
  const base = t(readyKey, { fileName: r.fileName, photoCount: r.photoCount ?? 0 });
  return r.photosMissing > 0 ? `${base} ${t('export.photos.missing', { n: r.photosMissing })}` : base;
}
