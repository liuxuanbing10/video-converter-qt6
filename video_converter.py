import tkinter as tk
from tkinter import filedialog
from tkinter import messagebox
import subprocess
import threading
import os


class VideoConverterApp:
    def __init__(self, root):
        self.root = root
        self.root.title('M4S转MP4转换器')
        self.root.geometry('600x400')
        
        self.selected_file = ''
        
        self.create_widgets()
    
    def create_widgets(self):
        # 文件路径显示标签
        self.file_label = tk.Label(self.root, text='文件路径：', anchor='w')
        self.file_label.grid(row=0, column=0, padx=10, pady=10, sticky='w')
        
        # 文件路径文本区域
        self.file_text = tk.Text(self.root, height=3, width=60, state='disabled')
        self.file_text.grid(row=1, column=0, columnspan=2, padx=10, pady=5)
        
        # 选择文件按钮
        self.select_button = tk.Button(self.root, text='选择文件', command=self.select_file)
        self.select_button.grid(row=2, column=0, padx=10, pady=10, sticky='w')
        
        # 转换按钮
        self.convert_button = tk.Button(self.root, text='转换', command=self.convert_video, state='disabled')
        self.convert_button.grid(row=2, column=1, padx=10, pady=10, sticky='e')
        
        # 状态信息标签
        self.status_label = tk.Label(self.root, text='状态：请选择文件', anchor='w')
        self.status_label.grid(row=3, column=0, columnspan=2, padx=10, pady=10, sticky='w')
        
        # 状态信息文本区域
        self.status_text = tk.Text(self.root, height=10, width=60, state='disabled')
        self.status_text.grid(row=4, column=0, columnspan=2, padx=10, pady=5)
    
    def select_file(self):
        file_path = filedialog.askopenfilename(
            title='选择M4S文件',
            filetypes=[('M4S文件', '*.m4s'), ('所有文件', '*.*')]
        )
        if file_path:
            self.selected_file = file_path
            self.update_file_text(file_path)
            self.update_status(f'已选择文件：{file_path}')
            self.convert_button.config(state='normal')
    
    def update_file_text(self, text):
        self.file_text.config(state='normal')
        self.file_text.delete(1.0, tk.END)
        self.file_text.insert(tk.END, text)
        self.file_text.config(state='disabled')
    
    def update_status(self, message):
        self.status_text.config(state='normal')
        self.status_text.insert(tk.END, message + '\n')
        self.status_text.see(tk.END)
        self.status_text.config(state='disabled')
        self.status_label.config(text=f'状态：{message}')
    
    def set_buttons_state(self, state):
        self.select_button.config(state=state)
        self.convert_button.config(state=state)
    
    def convert_video(self):
        if not self.selected_file:
            messagebox.showwarning('警告', '请先选择文件！')
            return
        
        # 在后台线程中执行转换
        thread = threading.Thread(target=self._convert_video_thread)
        thread.daemon = True
        thread.start()
    
    def _convert_video_thread(self):
        try:
            # 禁用按钮
            self.root.after(0, lambda: self.set_buttons_state('disabled'))
            self.root.after(0, lambda: self.update_status('开始转换...'))
            
            # 检查源文件是否存在
            if not os.path.exists(self.selected_file):
                raise FileNotFoundError(f'文件不存在：{self.selected_file}')
            
            # 构建输出文件路径
            input_dir = os.path.dirname(self.selected_file)
            input_filename = os.path.basename(self.selected_file)
            output_filename = os.path.splitext(input_filename)[0] + '.mp4'
            output_path = os.path.join(input_dir, output_filename)
            
            self.root.after(0, lambda: self.update_status(f'输出文件：{output_path}'))
            
            # 构建FFmpeg命令
            cmd = ['ffmpeg', '-i', self.selected_file, '-c', 'copy', '-y', output_path]
            
            self.root.after(0, lambda: self.update_status('正在执行FFmpeg转换...'))
            
            # 执行FFmpeg命令并捕获输出
            process = subprocess.Popen(
                cmd,
                stdout=subprocess.PIPE,
                stderr=subprocess.STDOUT,
                text=True,
                encoding='utf-8',
                errors='replace'
            )
            
            # 实时读取输出
            while True:
                output = process.stdout.readline()
                if output == '' and process.poll() is not None:
                    break
                if output:
                    self.root.after(0, lambda line=output.strip(): self.update_status(line))
            
            # 等待进程结束
            return_code = process.wait()
            
            if return_code == 0:
                self.root.after(0, lambda: self.update_status('转换成功！'))
                self.root.after(0, lambda: messagebox.showinfo('成功', f'视频转换成功！\n输出文件：{output_path}'))
            else:
                raise subprocess.CalledProcessError(return_code, cmd)
        
        except FileNotFoundError as e:
            error_msg = f'错误：{str(e)}'
            self.root.after(0, lambda: self.update_status(error_msg))
            self.root.after(0, lambda: messagebox.showerror('文件错误', error_msg))
        except PermissionError:
            error_msg = '错误：没有足够的权限访问文件或目录'
            self.root.after(0, lambda: self.update_status(error_msg))
            self.root.after(0, lambda: messagebox.showerror('权限错误', error_msg))
        except subprocess.CalledProcessError as e:
            error_msg = f'FFmpeg执行失败，返回码：{e.returncode}'
            self.root.after(0, lambda: self.update_status(error_msg))
            self.root.after(0, lambda: messagebox.showerror('转换错误', error_msg))
        except OSError as e:
            if 'No space left on device' in str(e) or '磁盘空间不足' in str(e):
                error_msg = '错误：磁盘空间不足'
            else:
                error_msg = f'系统错误：{str(e)}'
            self.root.after(0, lambda: self.update_status(error_msg))
            self.root.after(0, lambda: messagebox.showerror('系统错误', error_msg))
        except Exception as e:
            error_msg = f'发生未知错误：{str(e)}'
            self.root.after(0, lambda: self.update_status(error_msg))
            self.root.after(0, lambda: messagebox.showerror('错误', error_msg))
        finally:
            # 恢复按钮状态
            self.root.after(0, lambda: self.set_buttons_state('normal'))
            self.root.after(0, lambda: self.update_status('转换结束'))


def main():
    root = tk.Tk()
    app = VideoConverterApp(root)
    root.mainloop()


if __name__ == '__main__':
    main()
