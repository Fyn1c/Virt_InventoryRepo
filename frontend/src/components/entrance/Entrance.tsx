import { useState, type FormEvent } from "react";
import type { Goods } from "../table_goots_register/TableGootsRegister";

interface EntranceProps {
  isOpen: boolean;
  onClose: () => void;
  goods: Goods[];
  onSubmit: (data: {
    productId?: number;
    newProductName?: string;
    quantity: number;
  }) => Promise<void>;
}

export function Entrance({
  isOpen,
  onClose,
  goods,
  onSubmit,
}: EntranceProps) {
  const [mode, setMode] = useState<"existing" | "new">("existing");
  const [productId, setProductId] = useState("");
  const [productName, setProductName] = useState("");
  const [quantity, setQuantity] = useState("1");
  const [error, setError] = useState("");
  const [submitting, setSubmitting] = useState(false);

  if (!isOpen) return null;

  // Нормализация названий для сравнения
  const normalizeName = (name: string) =>
    name.trim().replace(/\s+/g, " ").toLocaleLowerCase("ru-RU");

  const handleSubmit = async (e: FormEvent) => {
    e.preventDefault();

    const qty = Number(quantity);

    if (mode === "existing" && !productId) {
      setError("Выберите товар");
      return;
    }

    if (mode === "new" && !productName.trim()) {
      setError("Введите наименование товара");
      return;
    }

    // Проверка на существование товара
    if (mode === "new") {
      const normalizedName = normalizeName(productName);

      const existingProduct = goods.find(
        (product) =>
          normalizeName(product.name) === normalizedName
      );

      if (existingProduct) {
        setError(
          `Товар «${existingProduct.name}» уже существует. Выберите его в списке существующих товаров.`
        );
        return;
      }
    }

    if (
      quantity.trim() === "" ||
      !Number.isInteger(qty) ||
      qty <= 0
    ) {
      setError("Количество должно быть целым числом больше нуля");
      return;
    }

    try {
      setSubmitting(true);
      setError("");

      await onSubmit({
        ...(mode === "existing"
          ? { productId: Number(productId) }
          : { newProductName: productName.trim() }),
        quantity: qty,
      });

      setProductId("");
      setProductName("");
      setQuantity("1");
      setMode("existing");
      onClose();
    } catch (e) {
      console.error("Ошибка прихода:", e);
      setError("Не удалось выполнить приход");
    } finally {
      setSubmitting(false);
    }
  };

  return (
    <div className="modal-overlay">
      <form className="modal" onSubmit={handleSubmit}>
        <h3>Приход товара</h3>

        <label>
          Тип товара:
          <select
            value={mode}
            onChange={(e) => {
              setMode(e.target.value as "existing" | "new");
              setError("");
            }}
          >
            <option value="existing">Существующий товар</option>
            <option value="new">Новый товар</option>
          </select>
        </label>

        {mode === "existing" ? (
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
                  {product.name}
                </option>
              ))}
            </select>
          </label>
        ) : (
          <label>
            Наименование нового товара:
            <input
              type="text"
              value={productName}
              onChange={(e) => {
                setProductName(e.target.value);
                setError("");
              }}
              placeholder="Введите название товара"
            />
          </label>
        )}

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
          <button type="submit" disabled={submitting}>
            {submitting ? "Отправка..." : "Приход"}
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
