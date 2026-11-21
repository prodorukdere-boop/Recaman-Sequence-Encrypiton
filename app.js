const encryptTab = document.getElementById("encryptTab");
const decryptTab = document.getElementById("decryptTab");
const sourceText = document.getElementById("sourceText");
const sourceLabel = document.getElementById("sourceLabel");
const inputHelp = document.getElementById("inputHelp");
const runButton = document.getElementById("runButton");
const buttonText = document.getElementById("buttonText");
const result = document.getElementById("result");
const resultState = document.getElementById("resultState");
const resultInfo = document.getElementById("resultInfo");
const copyButton = document.getElementById("copyButton");
const errorMessage = document.getElementById("errorMessage");
const charCount = document.getElementById("charCount");
let mode = "encrypt";
let lastResult = "";

function setMode(nextMode) {
  mode = nextMode;
  const encrypting = mode === "encrypt";
  encryptTab.classList.toggle("active", encrypting);
  decryptTab.classList.toggle("active", !encrypting);
  encryptTab.setAttribute("aria-selected", String(encrypting));
  decryptTab.setAttribute("aria-selected", String(!encrypting));
  sourceLabel.textContent = encrypting ? "Şifrelenecek metin" : "Çözülecek şifre";
  sourceText.placeholder = encrypting ? "Metninizi buraya yazın..." : "Örn. 17-19-22";
  inputHelp.textContent = encrypting
    ? "A–Z harfleri sayısal kodlara dönüştürülür."
    : "Şifre çözme sırasında şifrelemede kullanılan anahtar gerekir.";
  buttonText.textContent = encrypting ? "Metni Şifrele" : "Şifreyi Çöz";
  document.getElementById("buttonIcon").textContent = encrypting ? "✧" : "⌁";
  result.textContent = "Sonuç burada görüntülenecek.";
  resultState.textContent = "SONUÇ BEKLENİYOR";
  resultInfo.textContent = "İşlem tamamlandığında sonuç burada yer alır.";
  copyButton.disabled = true;
  errorMessage.textContent = "";
  lastResult = "";
}

encryptTab.addEventListener("click", () => setMode("encrypt"));
decryptTab.addEventListener("click", () => setMode("decrypt"));
sourceText.addEventListener("input", () => {
  charCount.textContent = `${sourceText.value.length} karakter`;
});

runButton.addEventListener("click", async () => {
  errorMessage.textContent = "";
  const key = document.getElementById("key").value.trim();
  const text = sourceText.value;
  if (key === "" || !Number.isInteger(Number(key))) {
    errorMessage.textContent = "Lütfen geçerli bir tam sayı anahtar değeri girin.";
    return;
  }
  if (!text.trim()) {
    errorMessage.textContent = "Lütfen işlem yapılacak metni girin.";
    return;
  }

  runButton.disabled = true;
  buttonText.textContent = "İşlem yapılıyor...";
  try {
    const response = await fetch(`/api/${mode}`, {
      method: "POST",
      headers: { "Content-Type": "application/x-www-form-urlencoded;charset=UTF-8" },
      body: new URLSearchParams({ text, key })
    });
    const data = await response.json();
    if (!response.ok) throw new Error(data.error || "İşlem sırasında bir hata oluştu.");
    lastResult = data.result;
    result.textContent = lastResult;
    resultState.textContent = "İŞLEM TAMAMLANDI";
    resultInfo.textContent = "İşlem C diliyle gerçekleştirildi.";
    copyButton.disabled = false;
  } catch (error) {
    errorMessage.textContent = error.message || "Sunucuya bağlanılamadı. C programının çalıştığını kontrol edin.";
  } finally {
    runButton.disabled = false;
    buttonText.textContent = mode === "encrypt" ? "Metni Şifrele" : "Şifreyi Çöz";
  }
});

copyButton.addEventListener("click", async () => {
  if (!lastResult) return;
  try {
    await navigator.clipboard.writeText(lastResult);
    copyButton.textContent = "✓ Kopyalandı";
    setTimeout(() => copyButton.textContent = "▢ Kopyala", 1500);
  } catch {
    errorMessage.textContent = "Kopyalama desteklenmiyor. Sonucu elle seçebilirsiniz.";
  }
});
