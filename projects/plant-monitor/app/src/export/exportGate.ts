// Export before delete. Plant removal: A-022, openapi.yaml /plants/{id} ("the app MUST show a warning first and offer the JSON/CSV export"). Account delete: NFR-07 + openapi.yaml /account ("Export (FR-A08) before deleting is the app's job, not enforced here"); A-022 is about plant removal, not the account.
// Account delete: allowed only after an export has run in this session AND the exact word is typed (unchanged).
// Plant removal: the owner decided on 28 Nov (supersedes A-106): the export is optional; the exact plant name is the only gate (canDeletePlant).
// Pure functions, tested in __tests__/exportGate.test.ts.
// Requirements: NFR-07 (delete removes all data, export first), FR-A08 (remove plant), FR-A01 (account delete: DeleteAccountScreen, 4.A2).
// There is NO skip option: the requirements (NFR-07, A-022 for plants) name none, and the OpenAPI says the app does the export first. A skip needs an owner decision (see the PR, Needs Arsany).
export interface DeleteGate {
  /** an export (GET /export) has completed successfully */
  exported: boolean;
  /** what the user typed in the confirmation field */
  typed: string;
  /** the name that must be typed exactly (plant name; account uses the word DELETE) */
  expected: string;
}

export function canDelete({ exported, typed, expected }: DeleteGate): boolean {
  return exported && typed.trim() === expected;
}

/** Plant removal (owner decision 28 Nov, supersedes A-106): the typed plant name is the only gate; an export is optional. */
export function canDeletePlant({ typed, expected }: { typed: string; expected: string }): boolean {
  return typed.trim() === expected;
}

/** Thrown when a delete is attempted while the gate is closed. The UI disables the button, but the guard lives here so a missed disable cannot delete (NFR-07). */
export class DeleteGateError extends Error {
  constructor() { super('delete blocked: export first and confirm'); this.name = 'DeleteGateError'; }
}

/** The only way the app deletes the account: runs `del` only when the gate is open, otherwise rejects with DeleteGateError and calls nothing. */
export async function deleteAccountGated(gate: DeleteGate, del: () => Promise<void>): Promise<void> {
  if (!canDelete(gate)) throw new DeleteGateError();
  await del();
}
