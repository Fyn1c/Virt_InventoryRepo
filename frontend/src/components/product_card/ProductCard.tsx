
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
  onDelete: (id: number) => Promise<void>;
}

// Преобразование числовых статусов в названия
const getStatusName = (
  status?: string | number | null
): string => {
  switch (String(status ?? "").trim().toLowerCase()) {
    case "1":
      return "На складе";

    case "2":
      return "Выдано";

    case "3":
      return "В резерве";

    default:
      return status == null || status === "" ? "—" : String(status);
  }
};

export function ProductCard({
  productId,
  onClose,
  onDelete,
}: ProductCardProps) {
  const [product, setProduct] = useState<ProductData | null>(null);
  const [loading, setLoading] = useState(false);
  const [error, setError] = useState("");

  const [showDeleteConfirm, setShowDeleteConfirm] = useState(false);
  const [deleting, setDeleting] = useState(false);
  const [deleteError, setDeleteError] = useState("");

  useEffect(() => {
    if (productId === null) {
      setProduct(null);
      return;
    }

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

  const handleDelete = async () => {
    if (!product) return;

    try {
      setDeleting(true);
      setDeleteError("");

      await onDelete(product.id);

      setShowDeleteConfirm(false);
      onClose();
    } catch (e) {
      console.error("Ошибка удаления товара:", e);
      setDeleteError("Не удалось удалить товар. Попробуйте ещё раз.");
    } finally {
      setDeleting(false);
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

              <p>
                Статус: {getStatusName(product.status)}
              </p>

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

                        <td>{operation.quantity ?? "—"}</td>

                        <td>
                          {getStatusName(operation.targetStatus)}
                        </td>
                      </tr>
                    ))}
                  </tbody>
                </table>
              </div>
            )}
          </>
        )}

        <div className="modal-actions">
          <button
            type="button"
            className="btn-danger"
            disabled={!product || loading}
            onClick={() => {
              setDeleteError("");
              setShowDeleteConfirm(true);
            }}
          >
            Удалить товар
          </button>

          <button type="button" onClick={onClose}>
            Закрыть
          </button>
        </div>

        {/* Окно подтверждения удаления */}
        {showDeleteConfirm && (
          <div
            className="delete-confirm-overlay"
            onClick={(e) => {
              e.stopPropagation();

              if (!deleting) {
                setShowDeleteConfirm(false);
              }
            }}
          >
            <div
              className="modal delete-confirm-modal"
              onClick={(e) => e.stopPropagation()}
            >
              <h3>Удалить товар?</h3>

              <p>
                Вы действительно хотите удалить товар
                <strong> «{product?.name}»</strong>?
              </p>

              <p>Это действие нельзя отменить.</p>

              {deleteError && (
                <span className="form-error">
                  {deleteError}
                </span>
              )}

              <div className="modal-actions">
                <button
                  type="button"
                  className="btn-outline"
                  disabled={deleting}
                  onClick={() => setShowDeleteConfirm(false)}
                >
                  Отмена
                </button>

                <button
                  type="button"
                  className="btn-danger"
                  disabled={deleting}
                  onClick={handleDelete}
                >
                  {deleting ? "Удаление..." : "Удалить"}
                </button>
              </div>
            </div>
          </div>
        )}
      </div>
    </div>
  );
}
