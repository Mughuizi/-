from fastapi import FastAPI
from fastapi.middleware.cors import CORSMiddleware
from pydantic import BaseModel
import pymysql
from datetime import date, timedelta
from decimal import Decimal

app = FastAPI()

app.add_middleware(
    CORSMiddleware,
    allow_origins=["*"],
    allow_methods=["*"],
    allow_headers=["*"],
)

# 数据库配置（改成你的 MySQL 密码）
DB_CONFIG = {
    "host": "localhost",
    "user": "root",
    "password": "123456",  # ⚠️ 改成你的 MySQL 密码
    "database": "library_db",
    "charset": "utf8mb4"
}

def get_db():
    return pymysql.connect(**DB_CONFIG)

# ========== API 接口 ==========

@app.get("/api/books")
def get_books(keyword: str = "", page: int = 1, page_size: int = 10):
    conn = get_db()
    cursor = conn.cursor(pymysql.cursors.DictCursor)
    
    offset = (page - 1) * page_size
    
    if keyword:
        cursor.execute("SELECT * FROM books WHERE title LIKE %s LIMIT %s OFFSET %s", 
                       (f"%{keyword}%", page_size, offset))
    else:
        cursor.execute("SELECT * FROM books LIMIT %s OFFSET %s", (page_size, offset))
    
    books = cursor.fetchall()
    
    if keyword:
        cursor.execute("SELECT COUNT(*) as total FROM books WHERE title LIKE %s", (f"%{keyword}%",))
    else:
        cursor.execute("SELECT COUNT(*) as total FROM books")
    total = cursor.fetchone()["total"]
    
    cursor.close()
    conn.close()
    
    return {"data": books, "total": total}

@app.get("/api/readers")
def get_readers(keyword: str = ""):
    conn = get_db()
    cursor = conn.cursor(pymysql.cursors.DictCursor)
    
    if keyword:
        cursor.execute("SELECT * FROM readers WHERE name LIKE %s OR student_id LIKE %s", 
                       (f"%{keyword}%", f"%{keyword}%"))
    else:
        cursor.execute("SELECT * FROM readers")
    
    readers = cursor.fetchall()
    cursor.close()
    conn.close()
    
    return {"data": readers}

@app.get("/api/borrow_records")
def get_borrow_records():
    conn = get_db()
    cursor = conn.cursor(pymysql.cursors.DictCursor)
    
    cursor.execute("""
        SELECT br.record_id, b.title, r.name, br.borrow_date, br.due_date, br.status
        FROM borrow_records br
        JOIN books b ON br.book_id = b.book_id
        JOIN readers r ON br.reader_id = r.reader_id
        ORDER BY br.borrow_date DESC
    """)
    
    records = cursor.fetchall()
    cursor.close()
    conn.close()
    
    return {"data": records}

@app.get("/api/overdue")
def get_overdue():
    conn = get_db()
    cursor = conn.cursor(pymysql.cursors.DictCursor)
    
    cursor.execute("""
        SELECT r.name, b.title, br.due_date, 
               DATEDIFF(CURDATE(), br.due_date) as overdue_days
        FROM borrow_records br
        JOIN readers r ON br.reader_id = r.reader_id
        JOIN books b ON br.book_id = b.book_id
        WHERE br.status = 'borrowed' AND br.due_date < CURDATE()
    """)
    
    overdue = cursor.fetchall()
    cursor.close()
    conn.close()
    
    return {"data": overdue}

# 修改为 GET 方法（Qt 用 GET 更方便）
@app.get("/api/login")
def login(username: str, password: str):
    conn = get_db()
    cursor = conn.cursor(pymysql.cursors.DictCursor)
    
    cursor.execute("SELECT username, role FROM users WHERE username = %s AND password = %s",
                   (username, password))
    user = cursor.fetchone()
    
    cursor.close()
    conn.close()
    
    if user:
        return {"success": True, "user": user}
    return {"success": False, "message": "用户名或密码错误"}

class BorrowRequest(BaseModel):
    book_id: int
    reader_id: int

@app.post("/api/borrow")
def borrow_book(req: BorrowRequest):
    conn = get_db()
    cursor = conn.cursor()
    
    cursor.execute("SELECT available_copies FROM books WHERE book_id = %s", (req.book_id,))
    result = cursor.fetchone()
    if not result or result[0] <= 0:
        cursor.close()
        conn.close()
        return {"success": False, "message": "该书已无可用副本"}
    
    cursor.execute("UPDATE books SET available_copies = available_copies - 1 WHERE book_id = %s", (req.book_id,))
    cursor.execute("UPDATE readers SET borrowed_count = borrowed_count + 1 WHERE reader_id = %s", (req.reader_id,))
    
    borrow_date = date.today()
    due_date = borrow_date + timedelta(days=30)
    
    cursor.execute("INSERT INTO borrow_records (book_id, reader_id, borrow_date, due_date, status) VALUES (%s, %s, %s, %s, 'borrowed')",
                   (req.book_id, req.reader_id, borrow_date, due_date))
    
    conn.commit()
    cursor.close()
    conn.close()
    
    return {"success": True, "message": f"借书成功！应还日期：{due_date}"}

@app.put("/api/return/{record_id}")
def return_book(record_id: int):
    conn = get_db()
    cursor = conn.cursor()
    
    cursor.execute("SELECT book_id, reader_id FROM borrow_records WHERE record_id = %s", (record_id,))
    result = cursor.fetchone()
    if result:
        book_id, reader_id = result
        cursor.execute("UPDATE books SET available_copies = available_copies + 1 WHERE book_id = %s", (book_id,))
        cursor.execute("UPDATE readers SET borrowed_count = borrowed_count - 1 WHERE reader_id = %s", (reader_id,))
    
    cursor.execute("UPDATE borrow_records SET return_date = %s, status = 'returned' WHERE record_id = %s",
                   (date.today(), record_id))
    
    conn.commit()
    cursor.close()
    conn.close()
    
    return {"success": True}

@app.delete("/api/books/{book_id}")
def delete_book(book_id: int):
    conn = get_db()
    cursor = conn.cursor()
    cursor.execute("DELETE FROM books WHERE book_id = %s", (book_id,))
    conn.commit()
    cursor.close()
    conn.close()
    return {"success": True}

@app.post("/api/readers")
def add_reader(reader: dict):
    conn = get_db()
    cursor = conn.cursor()
    
    cursor.execute("INSERT INTO readers (name, student_id, phone, email, max_borrow) VALUES (%s, %s, %s, %s, %s)",
                   (reader["name"], reader["student_id"], reader["phone"], reader["email"], reader["max_borrow"]))
    
    conn.commit()
    cursor.close()
    conn.close()
    return {"success": True}

@app.delete("/api/readers/{reader_id}")
def delete_reader(reader_id: int):
    conn = get_db()
    cursor = conn.cursor()
    cursor.execute("DELETE FROM readers WHERE reader_id = %s", (reader_id,))
    conn.commit()
    cursor.close()
    conn.close()
    return {"success": True}

if __name__ == "__main__":
    import uvicorn
    uvicorn.run(app, host="127.0.0.1", port=8000)