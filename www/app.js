// ============================================================
// TinyWebServer 前端交互逻辑
// 说明：
// - 服务端只支持 application/x-www-form-urlencoded 格式的表单提交
//   (对应 C++ 端 parseFormBody 的解析逻辑)，所以这里不能直接发 JSON,
//   要用 URLSearchParams 拼成 form 编码格式。
// - 服务端 /register、/login 返回的是 JSON 字符串，形如：
//   {"ok":true,"msg":"..."} 或 {"ok":false,"msg":"..."}
//   所以前端用 fetch 拿到文本后自己做一次简单 JSON.parse。
// ============================================================

const tabLogin = document.getElementById('tabLogin');
const tabRegister = document.getElementById('tabRegister');
const submitBtn = document.getElementById('submitBtn');
const usernameInput = document.getElementById('username');
const passwordInput = document.getElementById('password');
const msgDiv = document.getElementById('msg');

// 当前模式：'login' 或 'register'
let mode = 'login';

function switchMode(newMode) {
  mode = newMode;
  msgDiv.textContent = '';
  msgDiv.className = '';

  if (mode === 'login') {
    tabLogin.classList.add('active');
    tabRegister.classList.remove('active');
    submitBtn.textContent = '登录';
  } else {
    tabRegister.classList.add('active');
    tabLogin.classList.remove('active');
    submitBtn.textContent = '注册';
  }
}

tabLogin.addEventListener('click', () => switchMode('login'));
tabRegister.addEventListener('click', () => switchMode('register'));

submitBtn.addEventListener('click', async () => {
  const username = usernameInput.value.trim();
  const password = passwordInput.value.trim();

  if (!username || !password) {
    showMsg('用户名和密码不能为空', false);
    return;
  }

  const url = mode === 'login' ? '/login' : '/register';

  // 服务端按 application/x-www-form-urlencoded 解析 body，
  // 用 URLSearchParams 会自动拼成 username=xxx&password=xxx 格式。
  const body = new URLSearchParams({ username, password });

  submitBtn.disabled = true;
  showMsg('请求中...', true);

  try {
    const res = await fetch(url, {
      method: 'POST',
      headers: { 'Content-Type': 'application/x-www-form-urlencoded' },
      body
    });
    const text = await res.text();
    const data = JSON.parse(text);
    showMsg(data.msg || (data.ok ? '成功' : '失败'), data.ok);
  } catch (err) {
    showMsg('请求失败: ' + err.message, false);
  } finally {
    submitBtn.disabled = false;
  }
});

function showMsg(text, ok) {
  msgDiv.textContent = text;
  msgDiv.className = ok ? 'ok' : 'err';
}
