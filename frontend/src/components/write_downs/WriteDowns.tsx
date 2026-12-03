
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

        {error && (
          <span style={{ color: "red" }}>{error}</span>
        )}

        <div>
          <button type="submit" disabled={submitting}>
            {submitting ? "Отправка..." : "Списать"}
          </button>

          <button type="button" onClick={onClose}>
            Отмена
          </button>
        </div>
      </form>
    </div>
  );
}
