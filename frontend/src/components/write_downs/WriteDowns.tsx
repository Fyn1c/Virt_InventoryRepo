
import { useState, type FormEvent } from "react";
import type { Goods } from "../table_goots_register/TableGootsRegister";

interface WriteDownsProps {
  isOpen: boolean;
  onClose: () => void;
  goods: Goods[];
  onSubmit: (
    productId: number,
    quantity: number
  ) => void | Promise<void>;
}

export function WriteDowns({
  isOpen,
  onClose,
  goods,
  onSubmit,
}: WriteDownsProps) {
  const [productId, setProductId] = useState("");
  const [quantity, setQuantity] = useState("1");
  const [error, setError] = useState("");
  const [submitting, setSubmitting] = useState(false);

  if (!isOpen) return null;

  // Оставляем только товары со статусом "На складе"
  const availableGoods = goods.filter((product) => {
    const status = String(product.status ?? "")
      .trim()
      .toLowerCase();

    return status === "на складе" || status === "1";
  });

  const selectedProduct = availableGoods.find(
    (product) => product.id === Number(productId)
  );

  const handleSubmit = async (e: FormEvent) => {
    e.preventDefault();

    const qty = Number(quantity);

    if (!productId || !selectedProduct) {
      setError("Выберите товар со статусом «На складе»");
      return;
    }

    if (
      quantity.trim() === "" ||
      !Number.isInteger(qty) ||
      qty <= 0
    ) {
      setError("Количество должно быть целым числом больше нуля");
      return;
    }

    if (qty > selectedProduct.remains) {
      setError("Недостаточно товара для списания");
      return;
    }

    try {
      setSubmitting(true);
      setError("");

      await onSubmit(selectedProduct.id, qty);

      setProductId("");
      setQuantity("1");
      onClose();
    } catch (e) {
      console.error("Ошибка списания:", e);
      setError("Не удалось выполнить списание");
    } finally {
      setSubmitting(false);
    }
  };

  return (
    <div className="modal-overlay">
      <form className="modal" onSubmit={handleSubmit}>
        <h3>Списание товара</h3>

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

            {availableGoods.map((product) => (
              <option key={product.id} value={product.id}>
                {product.name} (остаток: {product.remains})
              </option>
            ))}
          </select>

          {availableGoods.length === 0 && (
            <span className="form-error">
              Нет товаров со статусом «На складе»
            </span>
          )}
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

        {error && (
          <span className="form-error">{error}</span>
        )}

        <div className="modal-actions">
          <button
            type="submit"
            disabled={submitting || availableGoods.length === 0}
          >
            {submitting ? "Отправка..." : "Списать"}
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
