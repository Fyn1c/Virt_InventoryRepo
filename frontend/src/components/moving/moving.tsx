
import { useState, type FormEvent } from "react";
import type { Goods } from "../table_goots_register/TableGootsRegister";

export type Status = 1 | 2 | 3;

export const STATUS_LABELS: Record<Status, string> = {
  1: "На складе",
  2: "Выдано",
  3: "В резерве",
};

interface MovingProps {
  isOpen: boolean;
  onClose: () => void;
  goods: Goods[];
  onSubmit?: (
    productId: number,
    quantity: number,
    status: Status
  ) => void | Promise<void>;
}

export function Moving({
  isOpen,
  onClose,
  goods,
  onSubmit,
}: MovingProps) {
  const [productId, setProductId] = useState("");
  const [status, setStatus] = useState<Status | "">("");
  const [error, setError] = useState("");
  const [submitting, setSubmitting] = useState(false);

  if (!isOpen) return null;

  const selectedProduct = goods.find(
    (product) => product.id === Number(productId)
  );

  const handleSubmit = async (e: FormEvent) => {
    e.preventDefault();

    if (!productId || !selectedProduct) {
      setError("Выберите товар");
      return;
    }

    const qty = selectedProduct.remains;

    if (!Number.isInteger(qty) || qty <= 0) {
      setError("Нет остатка для перемещения");
      return;
    }

    if (status === "") {
      setError("Выберите статус");
      return;
    }

    try {
      setSubmitting(true);
      setError("");

      // Передаём числовой статус: 1, 2 или 3
      await onSubmit?.(selectedProduct.id, qty, status);

      setProductId("");
      setStatus("");
      onClose();
    } catch (e) {
      console.error("Ошибка перемещения:", e);
      setError("Не удалось выполнить перемещение");
    } finally {
      setSubmitting(false);
    }
  };

  return (
    <div className="modal-overlay">
      <form className="modal" onSubmit={handleSubmit}>
        <h3>Перемещение товара</h3>

        <label>
          Наименование товара:
          <select
            value={productId}
            onChange={(e) => {
              setProductId(e.target.value);
              setError("");
            }}
          >
            <option value="">Выберите товар</option>
            {goods.map((product) => (
              <option key={product.id} value={product.id}>
                {product.name} (остаток: {product.remains})
              </option>
            ))}
          </select>
        </label>

        <label>
          Новый статус:
          <select
            value={status === "" ? "" : String(status)}
            onChange={(e) => {
              const value = e.target.value;

              if (value === "1" || value === "2" || value === "3") {
                setStatus(Number(value) as Status);
              } else {
                setStatus("");
              }

              setError("");
            }}
          >
            <option value="">Выберите статус</option>
            <option value="1">1 — На складе</option>
            <option value="2">2 — Выдано</option>
            <option value="3">3 — В резерве</option>
          </select>
        </label>

        {error && (
          <span className="form-error">{error}</span>
        )}

        <div className="modal-actions">
          <button type="submit" disabled={submitting}>
            {submitting ? "Отправка..." : "Переместить"}
          </button>

          <button
            type="button"
            className="btn-outline"
            onClick={onClose}
          >
            Отмена
          </button>
        </div>
      </form>
    </div>
  );
}
