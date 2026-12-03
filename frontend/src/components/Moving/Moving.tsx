
import { useState, type FormEvent } from "react";
import type { Goods } from "../table_goots_register/TableGootsRegister";

export type Status = "На складе" | "выдано" | "в резерве";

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
  const [quantity, setQuantity] = useState("1");
  const [status, setStatus] = useState<Status | "">("");
  const [error, setError] = useState("");
  const [submitting, setSubmitting] = useState(false);

  if (!isOpen) return null;

  const selectedProduct = goods.find(
    (product) => product.id === Number(productId)
  );

  const handleSubmit = async (e: FormEvent) => {
    e.preventDefault();

    const qty = Number(quantity);

    if (!productId || !selectedProduct) {
      setError("Выберите товар");
      return;
    }

    if (!quantity.trim() || !Number.isInteger(qty) || qty <= 0) {
      setError("Введите корректное количество");
      return;
    }

    if (qty > selectedProduct.remains) {
      setError("Недостаточно товара на складе");
      return;
    }

    if (!status) {
      setError("Выберите статус");
      return;
    }

    try {
      setSubmitting(true);
      setError("");

      await onSubmit?.(selectedProduct.id, qty, status);

      setProductId("");
      setQuantity("1");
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
    <div
      style={{
        position: "fixed",
        inset: 0,
        display: "flex",
        alignItems: "center",
        justifyContent: "center",
        zIndex: 1000,
        backgroundColor: "rgba(0, 0, 0, 0.5)",
      }}
    >
      <form
        onSubmit={handleSubmit}
        style={{
          background: "#fff",
          padding: 24,
          borderRadius: 8,
          width: "100%",
          maxWidth: 400,
          boxSizing: "border-box",
        }}
      >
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
          Количество:
          <input
            type="number"
            min="1"
            step="1"
            value={quantity}
            onChange={(e) => {
              setQuantity(e.target.value);
              setError("");
            }}
          />
        </label>

        <label>
          Новый статус:
          <select
            value={status}
            onChange={(e) => {
              setStatus(e.target.value as Status | "");
              setError("");
            }}
          >
            <option value="">Выберите статус</option>
            <option value="На складе">На складе</option>
            <option value="выдано">Выдано</option>
            <option value="в резерве">В резерве</option>
          </select>
        </label>

        {error && (
          <span style={{ color: "red" }}>{error}</span>
        )}

        <div>
          <button type="submit" disabled={submitting}>
            {submitting ? "Отправка..." : "Переместить"}
          </button>

          <button type="button" onClick={onClose}>
            Отмена
          </button>
        </div>
      </form>
    </div>
  );
}
