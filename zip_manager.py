import os
import zipfile
import tarfile
import threading
import tkinter as tk
from tkinter import ttk, filedialog, messagebox

class UltraLightArchiver:
    def __init__(self, root):
        self.root = root
        self.root.title("UltraLight Archiver (32/64-bit)")
        self.root.geometry("520x420")
        self.root.minsize(480, 380)

        self.file_path_var = tk.StringVar()
        self.dest_path_var = tk.StringVar()
        self.status_var = tk.StringVar(value="جاهز. اختر ملفاً أو مجلداً للبدء.")

        self.create_widgets()

    def create_widgets(self):
        main_frame = ttk.Frame(self.root, padding=12)
        main_frame.pack(fill=tk.BOTH, expand=True)

        file_frame = ttk.LabelFrame(main_frame, text=" 1. تحديد المصدر (ملف للفك أو مجلد للضغط) ", padding=10)
        file_frame.pack(fill=tk.X, pady=5)

        self.entry_file = ttk.Entry(file_frame, textvariable=self.file_path_var)
        self.entry_file.pack(side=tk.LEFT, fill=tk.X, expand=True, padx=(0, 5))

        btn_browse_file = ttk.Button(file_frame, text="استعراض...", command=self.browse_source)
        btn_browse_file.pack(side=tk.RIGHT)

        dest_frame = ttk.LabelFrame(main_frame, text=" 2. مسار الوجهة (مجلد الحفظ) ", padding=10)
        dest_frame.pack(fill=tk.X, pady=5)

        self.entry_dest = ttk.Entry(dest_frame, textvariable=self.dest_path_var)
        self.entry_dest.pack(side=tk.LEFT, fill=tk.X, expand=True, padx=(0, 5))

        btn_browse_dest = ttk.Button(dest_frame, text="اختر مجلد...", command=self.browse_destination)
        btn_browse_dest.pack(side=tk.RIGHT)

        action_frame = ttk.LabelFrame(main_frame, text=" 3. العمليات ", padding=10)
        action_frame.pack(fill=tk.X, pady=10)

        self.btn_extract = ttk.Button(action_frame, text="فك الضغط (Extract)", command=self.start_extract_thread)
        self.btn_extract.pack(side=tk.LEFT, expand=True, fill=tk.X, padx=5)

        self.btn_compress = ttk.Button(action_frame, text="ضغط إلى ZIP", command=self.start_compress_thread)
        self.btn_compress.pack(side=tk.RIGHT, expand=True, fill=tk.X, padx=5)

        progress_frame = ttk.Frame(main_frame)
        progress_frame.pack(fill=tk.X, pady=10)

        self.progress = ttk.Progressbar(progress_frame, orient="horizontal", mode="determinate", length=100)
        self.progress.pack(fill=tk.X, pady=(0, 5))

        self.lbl_status = ttk.Label(progress_frame, textvariable=self.status_var, font=("Tahoma", 9))
        self.lbl_status.pack(anchor=tk.W)

    def browse_source(self):
        path = filedialog.askopenfilename(title="اختر ملف أرشيف أو ملف للضغط")
        if not path:
            path = filedialog.askdirectory(title="أو اختر مجلداً لضغطه")
        if path:
            self.file_path_var.set(path)
            self.dest_path_var.set(os.path.dirname(path))

    def browse_destination(self):
        path = filedialog.askdirectory(title="اختر مجلد الحفظ")
        if path:
            self.dest_path_var.set(path)

    def set_controls_state(self, state):
        s = "disabled" if state == "disabled" else "normal"
        self.btn_extract.config(state=s)
        self.btn_compress.config(state=s)

    def start_extract_thread(self):
        src = self.file_path_var.get()
        dest = self.dest_path_var.get()

        if not src or not os.path.exists(src):
            messagebox.showerror("خطأ", "الرجاء اختيار ملف أرشيف صحيح لفك ضغطه!")
            return
        if not dest:
            messagebox.showerror("خطأ", "الرجاء تحديد مجلد الوجهة للاستخراج!")
            return

        self.set_controls_state("disabled")
        self.progress['value'] = 0
        threading.Thread(target=self.extract_archive, args=(src, dest), daemon=True).start()

    def extract_archive(self, src, dest):
        try:
            self.status_var.set("جاري قراءة الأرشيف...")
            if zipfile.is_zipfile(src):
                with zipfile.ZipFile(src, 'r') as zf:
                    namelist = zf.namelist()
                    total = len(namelist)
                    for i, member in enumerate(namelist):
                        zf.extract(member, dest)
                        pct = ((i + 1) / total) * 100
                        self.progress['value'] = pct
                        self.status_var.set(f"جاري الاستخراج: {i+1}/{total}")
            elif tarfile.is_tarfile(src):
                with tarfile.open(src, 'r:*') as tf:
                    members = tf.getmembers()
                    total = len(members)
                    for i, member in enumerate(members):
                        tf.extract(member, dest)
                        pct = ((i + 1) / total) * 100
                        self.progress['value'] = pct
                        self.status_var.set(f"جاري الاستخراج: {i+1}/{total}")
            else:
                raise Exception("صيغة غير مدعومة مباشرة أو ملف تالف. يرجى استخدام صيغ ZIP أو TAR/GZ.")

            self.status_var.set("تمت عملية الاستخراج بنجاح!")
            messagebox.showinfo("نجاح", "تم فك ضغط الملفات بنجاح.")
        except Exception as e:
            self.status_var.set("حدث خطأ أثناء الاستخراج.")
            messagebox.showerror("خطأ", str(e))
        finally:
            self.set_controls_state("normal")

    def start_compress_thread(self):
        src = self.file_path_var.get()
        dest_dir = self.dest_path_var.get()

        if not src or not os.path.exists(src):
            messagebox.showerror("خطأ", "الرجاء اختيار ملف أو مجلد لضغطه!")
            return

        base_name = os.path.basename(src.rstrip(os.sep))
        output_zip = os.path.join(dest_dir if dest_dir else os.path.dirname(src), f"{base_name}.zip")

        self.set_controls_state("disabled")
        self.progress['value'] = 0
        threading.Thread(target=self.compress_to_zip, args=(src, output_zip), daemon=True).start()

    def compress_to_zip(self, src, output_zip):
        try:
            self.status_var.set("جاري ضغط الملفات...")
            file_paths = []
            if os.path.isfile(src):
                file_paths.append((src, os.path.basename(src)))
            else:
                for root, dirs, files in os.walk(src):
                    for file in files:
                        full_path = os.path.join(root, file)
                        rel_path = os.path.relpath(full_path, os.path.dirname(src))
                        file_paths.append((full_path, rel_path))

            total = len(file_paths)
            if total == 0:
                raise Exception("المجلد المختار فارغ!")

            with zipfile.ZipFile(output_zip, 'w', zipfile.ZIP_DEFLATED) as zf:
                for i, (full_path, rel_path) in enumerate(file_paths):
                    zf.write(full_path, rel_path)
                    pct = ((i + 1) / total) * 100
                    self.progress['value'] = pct
                    self.status_var.set(f"جاري الضغط: {i+1}/{total}")

            self.status_var.set("تم الضغط بنجاح!")
            messagebox.showinfo("نجاح", f"تم إنشاء الأرشيف بنجاح في:\n{output_zip}")
        except Exception as e:
            self.status_var.set("حدث خطأ أثناء الضغط.")
            messagebox.showerror("خطأ", str(e))
        finally:
            self.set_controls_state("normal")

if __name__ == "__main__":
    root = tk.Tk()
    app = UltraLightArchiver(root)
    root.mainloop()
