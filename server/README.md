# Light IoT server

HTTP server that stores readings in PostgreSQL and serves a web dashboard.

## Setup

```bash
brew install postgresql@16 && brew services start postgresql@16   # macOS
psql -U postgres -f setup_db.sql                                  # once
python3 -m venv .venv && source .venv/bin/activate
pip install -r requirements.txt
export DATABASE_URL=postgresql://light_iot:change_me@localhost:5432/light_iot
python server.py
```

The table is created on first start. To keep data from an earlier database,
point `DATABASE_URL` at that database instead.

## API

| Method | Path | Description |
| --- | --- | --- |
| GET | `/` | Health check (server and database) |
| GET | `/dashboard` | Web dashboard |
| GET | `/api/readings?device_id=&limit=20` | History, newest first |
| GET | `/api/readings/latest?device_id=` | Latest reading |
| POST | `/api/readings` | `{"device_id":"...","lux":12.3,"mode":"CONT_H"}` |

The server has no authentication or TLS. Run it on a trusted LAN only.

## Useful queries

```sql
SELECT * FROM light_readings ORDER BY id DESC LIMIT 10;

-- Last hour
SELECT avg(lux), min(lux), max(lux), count(*)
FROM light_readings WHERE received_at > now() - interval '1 hour';

-- Delete data older than 7 days
DELETE FROM light_readings WHERE received_at < now() - interval '7 days';
```
