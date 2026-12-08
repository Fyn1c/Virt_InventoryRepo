
import { useEffect, useState } from "react";
import { getProduct } from "../../Api";
import type { Goods } from "../table_goots_register/TableGootsRegister";
import type { Jornals } from "../jornal/Jornal";

type ProductData = Goods & {
  operations: Jornals[];
};

interface ProductCardProps {
  productId: number | null;
  onClose: () => void;
}

export function ProductCard({
  productId,
  onClose,
}: ProductCardProps) {
  const [product, setProduct] = useState<ProductData | null>(null);
  const [loading, setLoading] = useState(false);
  const [error, setError] = useState("");

  useEffect(() => {
    if (productId === null) return;

    let cancelled = false;

    async function loadProduct() {
      try {
        setLoading(true);
        setError("");

        const data = await getProduct(productId!);

        if (!cancelled) {
          setProduct(data);
        }
      } catch (e) {
        console.error(e);
        if (!cancelled) {
          setError("Не удалось загрузить карточку товара");
        }
      } finally {
        if (!cancelled) {
          setLoading(false);
        }
      }
    }

    loadProduct();

    return () => {
      cancelled = true;
    };
  }, [productId]);

  if (productId === null) return null;

  const operationName = (type: string) => {
    switch (type) {
      case "income":
        return "Приход";
      case "write_down":
        return "Списание";
      case "moving":
        return "Перемещение";
      default:
        return type;
    }
  };

  return (
    <div className="modal-overlay" onClick={onClose}>
      <div
        className="modal product-card"
        onClick={(e) => e.stopPropagation()}
      >
        <div className="product-card-header">
          <h2>Карточка товара</h2>
          <button type="button" onClick={onClose}>
            ✕
          </button>
        </div>

        {loading && <p>Загрузка...</p>}

        {error && <p className="form-error">{error}</p>}

        {product && !loading && (
          <>
            <div className="product-info">
              <h3>{product.name}</h3>
              <p>ID: {product.id}</p>
              <p>Статус: {product.status || "—"}</p>
              <p>
                Остаток: <strong>{product.remains ?? 0}</strong>
              </p>
            </div>

            <h3>История операций</h3>

            {product.operations.length === 0 ? (
              <p>Операций пока нет</p>
            ) : (
              <div className="product-operations">
                <table>
                  <thead>
                    <tr>
                      <th>Дата</th>
                      <th>Операция</th>
                      <th>Количество</th>
                      <th>Статус</th>
                    </tr>
                  </thead>

                  <tbody>
                    {product.operations.map((operation) => (
                      <tr key={operation.id}>
                        <td>
                          {new Date(
                            operation.createdAt
                          ).toLocaleString("ru-RU")}
                        </td>
                        <td>{operationName(operation.type)}</td>
                        <td>{operation.quantity}</td>
                        <td>{operation.targetStatus || "—"}</td>
                      </tr>
                    ))}
                  </tbody>
                </table>
              </div>
            )}
          </>
        )}

        <div className="modal-actions">
          <button type="button" onClick={onClose}>
            Закрыть
          </button>
        </div>
      </div>
    </div>
  );
}
