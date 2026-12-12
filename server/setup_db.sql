-- SPDX-FileCopyrightText: 2026 Son
-- SPDX-License-Identifier: Apache-2.0
--
-- Run once:  psql -U postgres -f setup_db.sql
-- Replace 'change_me' and put the same password in DATABASE_URL.

CREATE ROLE light_iot WITH LOGIN PASSWORD 'change_me';
CREATE DATABASE light_iot OWNER light_iot ENCODING 'UTF8' TEMPLATE template0;
\c light_iot
GRANT ALL ON SCHEMA public TO light_iot;
