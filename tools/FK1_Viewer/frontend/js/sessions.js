// Sessions drawer: saved sessions, loose recordings to import, upload with progress.
import { api } from "./api.js";
import { escapeHtml, fmtBytes, fmtDuration } from "./format.js";
import { state } from "./state.js";

export class Sessions {
  constructor({ onOpen, toast }) {
    this.onOpen = onOpen;
    this.toast = toast;
    this.drawer = document.getElementById("drawer");
    this.list = document.getElementById("session-list");
    this.loose = document.getElementById("loose-list");
    this.bar = document.getElementById("upload-bar");
    const input = document.getElementById("file-input");
    input.addEventListener("change", () => { if (input.files[0]) this.upload(input.files[0]); input.value = ""; });
    const dz = document.getElementById("dropzone");
    dz.addEventListener("click", () => input.click());
    dz.addEventListener("dragover", (e) => { e.preventDefault(); dz.classList.add("over"); });
    dz.addEventListener("dragleave", () => dz.classList.remove("over"));
  }

  async open() {
    this.drawer.hidden = false;
    await this.refresh();
  }

  close() { this.drawer.hidden = true; }

  async refresh() {
    let data;
    try { data = await api.sessions(); } catch (err) { this.toast(err.message, true); return; }
    this.list.innerHTML = data.sessions.length ? data.sessions.map((s) => `
      <li class="item${s.id === state.sessionId ? " current" : ""}" data-id="${escapeHtml(s.id)}">
        <span class="when">${escapeHtml(s.id.replace("_", " ").replace(/-(\d\d)-(\d\d)(_\d+)?$/, ":$1:$2$3"))}</span>
        <span class="meta">${fmtDuration(s.duration_s || 0)}, firmware ${escapeHtml(s.fw_version || "?")}</span>
        ${s.sim_data ? `<span class="tag tag-sim">SIM</span>` : ""}
        ${s.lost_records ? `<span class="tag tag-lost">${s.lost_records} perdidos</span>` : ""}
      </li>`).join("") : `<li class="muted">Ninguna todavía</li>`;
    this.list.querySelectorAll("li[data-id]").forEach((li) =>
      li.addEventListener("click", () => { this.close(); this.onOpen(li.dataset.id); }));

    this.loose.innerHTML = data.loose.length ? data.loose.map((f) => `
      <li><span class="meta">${escapeHtml(f.name)}, ${fmtBytes(f.size_B)}</span>
        <button class="small" data-name="${escapeHtml(f.name)}">Importar</button></li>`).join("")
      : `<li class="muted">Ninguna (los .bin sueltos en logs/ aparecen aquí)</li>`;
    this.loose.querySelectorAll("button[data-name]").forEach((b) =>
      b.addEventListener("click", () => this.importLoose(b.dataset.name, b)));
  }

  async importLoose(name, button) {
    button.disabled = true;
    button.textContent = "Decodificando…";
    try {
      const res = await api.importLoose(name);
      this.close();
      this.onOpen(res.id);
      this.toast(res.existed ? "Ya estaba importada: abierta" : `Importada como ${res.id}`);
    } catch (err) {
      this.toast(err.message, true);
      button.disabled = false;
      button.textContent = "Importar";
    }
  }

  async upload(file) {
    if (!file.name.toLowerCase().endsWith(".bin")) { this.toast("Solo grabaciones .bin", true); return; }
    const fill = this.bar.querySelector(".upload-fill");
    const text = this.bar.querySelector(".upload-text");
    this.bar.hidden = false;
    const progress = (p) => {
      fill.style.width = `${Math.round(p * 100)}%`;
      text.textContent = p < 1 ? `Subiendo ${file.name}… ${Math.round(p * 100)} %`
        : `Decodificando ${file.name} y escribiendo los CSV…`;
    };
    progress(0);
    try {
      const res = await api.upload(file, progress);
      this.close();
      this.onOpen(res.id);
      this.toast(res.existed ? "Esta grabación ya estaba guardada: abierta" : `Guardada en logs/${res.id}`);
    } catch (err) {
      this.toast(`No se pudo subir: ${err.message}`, true);
    } finally {
      this.bar.hidden = true;
    }
  }
}
