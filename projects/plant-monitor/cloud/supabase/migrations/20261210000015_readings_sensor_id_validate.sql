-- A-214 (ADR-019a): second half of 20261210000014_readings_sensor_id.sql. That file adds readings_sensor_id_format NOT VALID.
-- This file validates it. Lock: SHARE UPDATE EXCLUSIVE, so reads and writes of readings continue during the scan.
-- Why a separate file: a VALIDATE in the same transaction as the ADD would run under the ACCESS EXCLUSIVE lock taken by the ADD.
-- Safe on any data: the column is new, so every existing row is NULL, and the CHECK accepts NULL.
-- Forward-only. Rollback is a new migration (see the PR body).
alter table public.readings validate constraint readings_sensor_id_format;
