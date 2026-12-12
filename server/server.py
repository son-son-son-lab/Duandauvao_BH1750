# SPDX-FileCopyrightText: 2026 Son
# SPDX-License-Identifier: Apache-2.0
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer  # may chu HTTP
from urllib.parse import urlparse, parse_qs
from pathlib import Path
from zoneinfo import ZoneInfo
import json
import math
import os
import re
import sys

import psycopg  # driver PostgreSQL
from psycopg_pool import ConnectionPool     # pool ket noi, dung chung giua cac luong

# CAU HINH SERVER
HOST = os.environ.get("HOST", "0.0.0.0")
PORT = int(os.environ.get("PORT", "8000"))

# CAU HINH DATABASE
DATABASE_URL = os.environ.get(
    "DATABASE_URL",
    "postgresql://light_iot:change_me@localhost:5432/light_iot",
)
# CAU HINH SCHEMA + DASHBOARD
SCHEMA_FILE = Path(__file__).with_name("schema.sql")
DASHBOARD_FILE = Path(__file__).with_name("web_dashboard.html")

LOCAL_TIMEZONE = ZoneInfo("Asia/Ho_Chi_Minh")

# Che do do hop le: chu cai/so/gach duoi, toi da 32 ky tu (ESP32 gui CONT_H, ONCE_L, ...)
MODE_PATTERN = re.compile(r"^[A-Za-z0-9_]{1,32}$")

# Gioi han kich thuoc body POST de client loi khong lam day bo nho
MAX_BODY_BYTES = 4096

# POOL KET NOI DATABASE
pool = None                  # khoi tao trong init_db()

# DATABASE
# Ket noi database va tao bang neu chua co, dung ConnectionPool de cac luong co the dung chung ket noi
def init_db():
    """Mo pool ket noi va tao/nang cap bang neu can."""
    global pool
    pool = ConnectionPool(DATABASE_URL, min_size=1, max_size=5, open=False)
    pool.open()
    pool.wait(timeout=10)    # bao loi neu khong ket noi duoc DB

    with pool.connection() as conn:
        conn.execute(SCHEMA_FILE.read_text(encoding="utf-8"))

# HAM THAO TAC VOI DATABASE
# Luu 1 ban ghi doc anh sang, tra ve (id, device_id, lux, received_at, mode)
def insert_reading(device_id, lux, mode):
    """Luu 1 ban ghi, tra ve (id, device_id, lux, received_at, mode)."""
    with pool.connection() as conn:
        return conn.execute(
            """
            INSERT INTO light_readings (device_id, lux, mode)
            VALUES (%s, %s, %s)
            RETURNING id, device_id, lux, received_at, mode
            """,
            (device_id, lux, mode),
        ).fetchone()

# Lay lich su doc anh sang, tra ve list(id, device_id, lux, received_at, mode)
def query_readings(device_id, limit):
    """Lay lich su doc anh sang, tra ve list(id, device_id, lux, received_at, mode)."""
    with pool.connection() as conn:
        # neu device_id duoc truyen vao, lay lich su cua thiet bi do, nguoc lai lay lich su tat ca cac thiet bi
        if device_id:
            cur = conn.execute(
                """
                SELECT id, device_id, lux, received_at, mode FROM light_readings
                WHERE device_id = %s ORDER BY received_at DESC, id DESC LIMIT %s
                """,
                (device_id, limit),
            )
        else:
            cur = conn.execute(
                """
                SELECT id, device_id, lux, received_at, mode FROM light_readings
                ORDER BY received_at DESC, id DESC LIMIT %s
                """,
                (limit,),
            )
        return cur.fetchall()

# Kiem tra ket noi database, bao loi neu khong ket noi duoc
def db_ping():
    with pool.connection() as conn:
        conn.execute("SELECT 1")

# Chuyen 1 ban ghi tu tuple sang dang python dict de tra ve JSON
def row_to_dict(row):
    """(id, device_id, lux, received_at, mode) -> dict de tra ve JSON."""
    return {
        "id": row[0],
        "device_id": row[1],
        "lux": row[2],
        "received_at": row[3].astimezone(LOCAL_TIMEZONE).isoformat(),
        "mode": row[4],
    }


# LOP BAO LOI HTTP DUNG DE THOAT SOM KHOI HAM XU LI
class ApiError(Exception):
    def __init__(self, status_code, message):
        super().__init__(message)
        self.status_code = status_code
        self.message = message


# XAY DUNG LOP HANDLER DE XU LY CAC REQUEST HTTP
class LightIoTHandler(BaseHTTPRequestHandler):

    # Ham gui JSON tra ve cho client
    def send_json(self, status_code, payload):
        response_body = json.dumps(payload).encode("utf-8")   # dict -> json -> bytes

        # Gui header gom status_code, content-type, content-length
        self.send_response(status_code)
        self.send_header("content-type", "application/json; charset=utf-8")
        self.send_header("content-length", str(len(response_body)))
        self.end_headers()
        # Gui body
        self.wfile.write(response_body)

    # Gui trang web dashboard (cung origin voi API nen khong can CORS)
    def send_dashboard(self):
        try:
            body = DASHBOARD_FILE.read_bytes()
        except OSError:
            raise ApiError(404, "web_dashboard.html not found next to server.py")
        self.send_response(200)
        self.send_header("content-type", "text/html; charset=utf-8")
        self.send_header("content-length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    # Doc va kiem tra body POST, tra ve dict
    def read_json_body(self):
        # Kiem tra Content-Type
        media_type = self.headers.get("content-type", "").split(";")[0].strip().lower()
        if media_type != "application/json":
            raise ApiError(415, "Content-Type must be application/json")

        # Kiem tra kich thuoc body
        try:
            length = int(self.headers.get("content-length", "0"))
        except ValueError:
            raise ApiError(400, "Invalid Content-Length")

        if length <= 0:
            raise ApiError(400, "Request body is empty")
        if length > MAX_BODY_BYTES:
            raise ApiError(413, "Request body is too large")

        # Doc body va chuyen sang dict: bytes -> str -> dict
        try:
            data = json.loads(self.rfile.read(length).decode("utf-8"))
        except (UnicodeDecodeError, json.JSONDecodeError):
            raise ApiError(400, "Body is not valid JSON")

        if not isinstance(data, dict):
            raise ApiError(400, "JSON body must be an object")

        return data

    # Kiem tra device_id, lux, mode, tra ve (device_id, lux, mode)
    def validate_reading(self, data):
        device_id = data.get("device_id")
        if not isinstance(device_id, str) or not device_id.strip():
            raise ApiError(400, "device_id must be a non-empty string")

        device_id = device_id.strip()

        lux = data.get("lux")
        if isinstance(lux, bool) or not isinstance(lux, (int, float)):
            raise ApiError(400, "lux must be a number")
        lux = float(lux)
        if not math.isfinite(lux):
            raise ApiError(400, "lux must be finite")
        if lux < 0:
            raise ApiError(400, "lux must be greater than or equal to 0")

        # mode la tuy chon: thieu hoac rong -> NULL (tuong thich firmware cu)
        mode = data.get("mode")
        if mode in (None, ""):
            mode = None
        elif not isinstance(mode, str) or not MODE_PATTERN.match(mode):
            raise ApiError(400, "mode must be 1-32 characters: letters, digits, underscore")

        return device_id, lux, mode


    # GET
    def do_GET(self):
        try:
            # Phan tich URL va query string
            url = urlparse(self.path)
            query = parse_qs(url.query)

            # Get /  -> kiem tra server + ket noi DB
            if url.path == "/":
                try:
                    db_ping()
                    database = "ok"
                except psycopg.Error:
                    database = "unavailable"
                self.send_json(200 if database == "ok" else 503, {
                    "status": "ok" if database == "ok" else "degraded",
                    "service": "Light IoT HTTP Server",
                    "database": database,
                })
                return

            # GET /dashboard -> trang web hien thi du lieu do
            if url.path == "/dashboard":
                self.send_dashboard()
                return

            # GET /api/readings?device_id=...&limit=20 -> lay lich su doc anh sang, tra ve JSON
            if url.path == "/api/readings":
                device_id = query.get("device_id", [None])[0]
                try:
                    limit = int(query.get("limit", ["20"])[0])
                except ValueError:
                    raise ApiError(400, "limit must be an integer")
                limit = max(1, min(limit, 1000))

                rows = query_readings(device_id, limit)
                self.send_json(200, {
                    "count": len(rows),
                    "data": [row_to_dict(r) for r in rows],
                })
                return

            # GET /api/readings/latest?device_id=... -> lay doc anh sang moi nhat, tra ve JSON
            if url.path == "/api/readings/latest":
                device_id = query.get("device_id", [None])[0]
                rows = query_readings(device_id, 1)
                if not rows:
                    raise ApiError(404, "No readings found")
                self.send_json(200, {"data": row_to_dict(rows[0])})
                return

            raise ApiError(404, "Endpoint not found")

        except ApiError as e:
            self.send_json(e.status_code, {"error": e.message})
        except psycopg.Error as e:
            print(f"[DB ERROR] {e}", file=sys.stderr)
            self.send_json(503, {"error": "Database unavailable"})


    # POST /api/readings  -> nhan du lieu cam bien tu ESP32 va luu vao PostgreSQL
    def do_POST(self):
        try:
            if urlparse(self.path).path != "/api/readings":
                raise ApiError(404, "Endpoint not found")

            data = self.read_json_body()
            device_id, lux, mode = self.validate_reading(data)

            # Luu vao database va tra ve ban ghi moi duoc luu
            row = insert_reading(device_id, lux, mode)
            record = row_to_dict(row)

            # Hien thi tren Terminal
            print("\n NEW LIGHT READING ")
            print(json.dumps(record))
            # Gui tra ve cho client
            self.send_json(201, {"status": "created", "data": record})

        # Xu ly loi va gui tra ve cho client
        except ApiError as e:
            self.send_json(e.status_code, {"error": e.message})
        except psycopg.Error as e:
            print(f"[DB ERROR] {e}", file=sys.stderr)
            self.send_json(503, {"error": "Database unavailable"})


#MAIN
if __name__ == "__main__":
    print("\nLight IoT HTTP Server")
    print("Connecting to PostgreSQL...")
    try:
        # Khoi tao ket noi den database
        init_db()
    except Exception as e:
        print(f"Cannot connect to PostgreSQL: {e}", file=sys.stderr)
        print("Kiem tra DATABASE_URL va dam bao PostgreSQL dang chay.", file=sys.stderr)
        sys.exit(1)
    print("PostgreSQL connected, schema ready.")

    # Khoi tao va chay server HTTP
    with ThreadingHTTPServer((HOST, PORT), LightIoTHandler) as server:
        print(f"Address:   http://{HOST}:{PORT}")
        print(f"API:       http://{HOST}:{PORT}/api/readings")
        print(f"Dashboard: http://{HOST}:{PORT}/dashboard")
        print("Server running...")

        try:
            server.serve_forever()
        except KeyboardInterrupt:
            print("\nStopping server...")
        finally:
            if pool is not None:
                pool.close()
            print("Server stopped.")
