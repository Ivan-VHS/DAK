"""Desktop panel for explicit device and driver transactions."""
from __future__ import annotations

import json
import os
import tkinter as tk
from tkinter import filedialog, messagebox, simpledialog, ttk
from typing import Any

from .device_management import (
    DeviceManagementError,
    DeviceManagementService,
    ManagementPlan,
)


class DeviceManagementPanel(ttk.Frame):
    """A user-confirmed Windows device/driver control surface."""

    def __init__(
        self,
        master: tk.Misc,
        *,
        service: DeviceManagementService | None = None,
    ) -> None:
        super().__init__(master, padding=12)
        self.service = service or DeviceManagementService()
        self._device_rows: dict[str, dict[str, Any]] = {}
        self._latest_transaction: dict[str, Any] | None = None
        self._build()
        self.refresh_all()

    def _build(self) -> None:
        heading = ttk.Label(
            self,
            text="Управление устройствами и драйверами",
            style="Title.TLabel",
        )
        heading.pack(anchor="w", pady=(0, 6))
        ttk.Label(
            self,
            text=(
                "Windows PnP и Driver Store. Каждое изменение требует отдельного плана, "
                "повторной проверки состояния, явного подтверждения и прав администратора. "
                "Автоматического повышения прав нет."
            ),
            style="Muted.TLabel",
            wraplength=1000,
        ).pack(anchor="w", pady=(0, 10))

        controls = ttk.Frame(self)
        controls.pack(fill="x", pady=(0, 8))
        ttk.Button(
            controls, text="Обновить устройства и драйверы",
            command=self.refresh_all, style="Primary.TButton",
        ).pack(side="left")
        ttk.Button(
            controls, text="Включить", command=lambda: self._device_action("device.enable"),
        ).pack(side="left", padx=(8, 0))
        ttk.Button(
            controls, text="Отключить", command=lambda: self._device_action("device.disable"),
        ).pack(side="left", padx=(8, 0))
        ttk.Button(
            controls, text="Перезапустить", command=lambda: self._device_action("device.restart"),
        ).pack(side="left", padx=(8, 0))

        columns = ("name", "class", "status", "version", "instance")
        self.devices = ttk.Treeview(self, columns=columns, show="headings", height=9)
        labels = {
            "name": ("Устройство", 230),
            "class": ("Класс", 90),
            "status": ("Состояние", 100),
            "version": ("Версия драйвера", 120),
            "instance": ("Экземпляр PnP", 390),
        }
        for key, (label, width) in labels.items():
            self.devices.heading(key, text=label)
            self.devices.column(key, width=width, minwidth=70, stretch=True)
        self.devices.pack(fill="both", expand=True)
        self.devices.bind("<Double-1>", lambda _event: self._show_selected_device())

        driver_panel = ttk.LabelFrame(self, text="Driver Store", padding=8)
        driver_panel.pack(fill="both", expand=True, pady=(10, 0))
        actions = ttk.Frame(driver_panel)
        actions.pack(fill="x", pady=(0, 6))
        ttk.Button(
            actions, text="Добавить пакет в Driver Store…",
            command=self._stage_driver,
        ).pack(side="left")
        ttk.Button(
            actions, text="Установить / обновить…",
            command=self._install_driver, style="Primary.TButton",
        ).pack(side="left", padx=(8, 0))
        ttk.Button(
            actions, text="Удалить неиспользуемый пакет…",
            command=self._remove_driver,
        ).pack(side="left", padx=(8, 0))
        self.rollback_button = ttk.Button(
            actions, text="Откатить последнее изменение",
            command=self._rollback_latest, state="disabled",
        )
        self.rollback_button.pack(side="right")
        self.driver_list = tk.Text(driver_panel, height=7, wrap="word", state="disabled")
        self.driver_list.pack(fill="both", expand=True)

        self.status_var = tk.StringVar(value="Ожидание инвентаризации Windows.")
        ttk.Label(self, textvariable=self.status_var, style="Muted.TLabel").pack(
            anchor="w", pady=(8, 0)
        )

    def _write_driver_list(self, rows: list[dict[str, Any]]) -> None:
        self.driver_list.configure(state="normal")
        self.driver_list.delete("1.0", "end")
        if not rows:
            self.driver_list.insert("end", "Driver Store не вернул опубликованные пакеты.\n")
        for row in rows:
            self.driver_list.insert(
                "end",
                " · ".join(
                    str(row.get(key) or "неизвестно")
                    for key in ("published_name", "provider", "class", "version")
                ) + "\n",
            )
        self.driver_list.configure(state="disabled")

    def refresh_all(self) -> None:
        if os.name != "nt":
            self.status_var.set("Управление устройствами и драйверами доступно в Windows.")
            self._write_driver_list([])
            return
        try:
            rows = self.service.device_provider()
            driver_state = self.service._driver_state()
        except (DeviceManagementError, OSError, RuntimeError, ValueError) as error:
            self.status_var.set(f"Инвентаризация не завершена: {error}")
            messagebox.showerror("OPlague · Управление", str(error), parent=self)
            return

        self._device_rows.clear()
        self.devices.delete(*self.devices.get_children())
        for index, row in enumerate(rows):
            instance = str(row.get("instance_id") or row.get("pnp_id") or "")
            key = f"device-{index}"
            self._device_rows[key] = dict(row)
            self.devices.insert(
                "", "end", iid=key,
                values=(
                    row.get("name", "Unknown device"),
                    row.get("class", "Unknown"),
                    row.get("status", "Unknown"),
                    row.get("driver_version", "Unknown"),
                    instance,
                ),
            )
        self._write_driver_list(driver_state["drivers"])
        recent = self.service.recent_transactions(limit=1)
        self._latest_transaction = recent[-1] if recent else None
        self._update_rollback_button()
        self.status_var.set(
            f"Устройств: {len(rows)} · пакетов Driver Store: {len(driver_state['drivers'])}"
        )

    def _selected_device(self) -> dict[str, Any] | None:
        selection = self.devices.selection()
        if len(selection) != 1:
            messagebox.showinfo(
                "Выбор устройства", "Выберите ровно одно устройство в таблице.",
                parent=self,
            )
            return None
        return self._device_rows.get(selection[0])

    def _show_selected_device(self) -> None:
        row = self._selected_device()
        if row is not None:
            messagebox.showinfo(
                "Сведения об устройстве",
                json.dumps(row, ensure_ascii=False, indent=2),
                parent=self,
            )

    def _confirm_plan(self, plan: ManagementPlan) -> dict[str, Any] | None:
        details = {
            "Операция": plan.operation,
            "Устройство": plan.target_instance_id or "не задано",
            "Пакет": plan.package_reference or "не задан",
            "SHA-256": plan.package_sha256 or "не применимо",
            "Затронутые объекты": list(plan.affected_devices),
            "Предупреждения": list(plan.warnings),
            "Истекает UTC": plan.expires_utc,
        }
        message = (
            "План изменения системы:\n\n"
            + json.dumps(details, ensure_ascii=False, indent=2)
            + "\n\nПродолжить только после проверки цели и предупреждений."
        )
        if not messagebox.askokcancel(
            "Проверка плана", message, icon="warning", parent=self
        ):
            return None

        challenge = simpledialog.askstring(
            "Подтверждение изменения",
            f"Введите точно: {plan.confirmation}",
            parent=self,
        )
        if challenge is None:
            return None
        try:
            result = self.service.apply_plan(plan, challenge)
        except (DeviceManagementError, OSError, RuntimeError, ValueError) as error:
            self.status_var.set(f"Операция не выполнена: {error}")
            messagebox.showerror("Операция отклонена", str(error), parent=self)
            return None

        self.status_var.set(
            f"{plan.operation}: {result.get('status', 'unknown')} "
            f"· verified={result.get('verified', False)}"
        )
        messagebox.showinfo(
            "Результат операции",
            json.dumps(result, ensure_ascii=False, indent=2),
            parent=self,
        )
        self.refresh_all()
        return result

    def _update_rollback_button(self) -> None:
        record = self._latest_transaction or {}
        operation = record.get("operation")
        reversible_device = (
            operation in {"device.enable", "device.disable"}
            and record.get("status") == "completed"
        )
        reversible_driver = (
            operation == "driver.install"
            and record.get("rollback_available") is True
            and record.get("verified") is True
        )
        if reversible_device or reversible_driver:
            self.rollback_button.configure(state="normal")
        else:
            self.rollback_button.configure(state="disabled")

    def _rollback_latest(self) -> None:
        record = self._latest_transaction
        if not record:
            return
        transaction_id = str(record.get("transaction_id") or "")
        operation = record.get("operation")
        if operation in {"device.enable", "device.disable"}:
            try:
                plan = self.service.prepare_device_rollback(transaction_id)
            except (DeviceManagementError, OSError, RuntimeError, ValueError) as error:
                messagebox.showerror("Откат устройства отклонён", str(error), parent=self)
                return
            self._confirm_plan(plan)
            return

        if operation == "driver.install" and record.get("rollback_available") is True:
            expected = f"ROLLBACK {transaction_id[:6].upper()}"
            if not messagebox.askokcancel(
                "Откат драйвера",
                "OPlague проверит, что обновлённый пакет используется только этим устройством, "
                "затем удалит его привязку и восстановит экспортированный предыдущий пакет.\n\n"
                "Откат может завершиться отказом Windows; в этом случае потребуется ручное восстановление.",
                icon="warning",
                parent=self,
            ):
                return
            challenge = simpledialog.askstring(
                "Подтверждение отката",
                f"Введите точно: {expected}",
                parent=self,
            )
            if challenge is None:
                return
            try:
                result = self.service.rollback_driver_install(transaction_id, challenge)
            except (DeviceManagementError, OSError, RuntimeError, ValueError) as error:
                messagebox.showerror("Откат не выполнен", str(error), parent=self)
                return
            self.status_var.set(
                f"Откат драйвера: {result.get('status')} · verified={result.get('verified', False)}"
            )
            messagebox.showinfo(
                "Результат отката",
                json.dumps(result, ensure_ascii=False, indent=2),
                parent=self,
            )
            self.refresh_all()

    def _device_action(self, operation: str) -> None:
        row = self._selected_device()
        if row is None:
            return
        instance_id = str(row.get("instance_id") or row.get("pnp_id") or "")
        if not instance_id:
            messagebox.showerror(
                "Управление устройством",
                "У выбранного элемента нет точного PnP instance ID.",
                parent=self,
            )
            return
        try:
            plan = self.service.prepare_device_action(operation, instance_id)
        except (DeviceManagementError, OSError, RuntimeError, ValueError) as error:
            messagebox.showerror("План устройства отклонён", str(error), parent=self)
            return
        self._confirm_plan(plan)

    def _choose_inf(self) -> str | None:
        selected = filedialog.askopenfilename(
            parent=self,
            title="Выберите INF-файл драйвера",
            filetypes=[("Windows driver INF", "*.inf"), ("All files", "*.*")],
        )
        return selected or None

    def _stage_driver(self) -> None:
        path = self._choose_inf()
        if not path:
            return
        try:
            plan = self.service.prepare_driver_stage(path)
        except (DeviceManagementError, OSError, RuntimeError, ValueError) as error:
            messagebox.showerror("Пакет не прошёл проверку", str(error), parent=self)
            return
        self._confirm_plan(plan)

    def _install_driver(self) -> None:
        path = self._choose_inf()
        if not path:
            return
        try:
            plan = self.service.prepare_driver_install(path)
        except (DeviceManagementError, OSError, RuntimeError, ValueError) as error:
            messagebox.showerror("Установка не подготовлена", str(error), parent=self)
            return
        self._confirm_plan(plan)

    def _remove_driver(self) -> None:
        published_name = simpledialog.askstring(
            "Удалить пакет драйвера",
            "Введите точное имя неиспользуемого пакета Driver Store, например oem42.inf:",
            parent=self,
        )
        if not published_name:
            return
        try:
            plan = self.service.prepare_driver_removal(published_name.strip())
        except (DeviceManagementError, OSError, RuntimeError, ValueError) as error:
            messagebox.showerror("Удаление пакета отклонено", str(error), parent=self)
            return
        self._confirm_plan(plan)


__all__ = ["DeviceManagementPanel"]
