import React, { useEffect, useState } from "react";
import type { Goods } from "../table_goots_register/TableGootsRegister";

export type Jornals = {
  id: number;
  productId: number;
  type: string;
  quantity: number;
  targetStatus?: number;
  createdAt: string;
};

type Props = {
  data: Jornals[];
  goods: Goods[];
};

const PAGE_SIZE = 20;

const getStatusName = (status?: number) => {
  switch (status) {
    case 1:
      return "На складе";
    case 2:
      return "Выдано";
    case 3:
      return "В резерве";
    default:
      return "—";
  }
};

export const Jornal: React.FC<Props> = ({ data, goods }) => {
  const [currentPage, setCurrentPage] = useState(1);

  const totalPages = Math.max(
    1,
    Math.ceil(data.length / PAGE_SIZE)
  );
  useEffect(() => {
    setCurrentPage((page) => Math.min(page, totalPages));
  }, [totalPages]);

  const startIndex = (currentPage - 1) * PAGE_SIZE;

  const pageData = data.slice(
    startIndex,
    startIndex + PAGE_SIZE
  );

  const getOperationName = (type: string) => {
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
    <>
      <table>
        <thead>
          <tr>
            <th>ID</th>
            <th>Дата</th>
            <th>Товар</th>
            <th>Тип</th>
            <th>Количество</th>
            <th>Статус-результат</th>
          </tr>
        </thead>

        <tbody>
          {data.length === 0 ? (
            <tr>
              <td colSpan={6} className="empty-row">
                Операций пока нет
              </td>
            </tr>
          ) : (
            pageData.map((item) => {
              const product = goods.find(
                (good) => good.id === item.productId
              );

              return (
                <tr key={item.id}>
                  <td>{item.id}</td>

                  <td>
                    {new Date(item.createdAt).toLocaleString("ru-RU")}
                  </td>

                  <td>
                    {product?.name ?? `Товар #${item.productId}`}
                  </td>

                  <td>
                    <span className={`badge badge-${item.type}`}>
                      {getOperationName(item.type)}
                    </span>
                  </td>

                  <td className="num">{item.quantity}</td>

                  <td>{getStatusName(item.targetStatus)}</td>
                </tr>
              );
            })
          )}
        </tbody>
      </table>

      {/* Постраничная навигация */}
      {data.length > 0 && (
        <div className="journal-pagination">
          <span className="journal-pagination-info">
            Показано {startIndex + 1}–
            {Math.min(startIndex + PAGE_SIZE, data.length)}
            {" "}из {data.length} операций
          </span>

          <div className="journal-pagination-controls">
            <button
              type="button"
              className="btn-outline"
              disabled={currentPage === 1}
              onClick={() => setCurrentPage(1)}
            >
              «
            </button>

            <button
              type="button"
              className="btn-outline"
              disabled={currentPage === 1}
              onClick={() => setCurrentPage((page) => page - 1)}
            >
              Назад
            </button>

            <span className="journal-page-number">
              {currentPage} / {totalPages}
            </span>

            <button
              type="button"
              className="btn-outline"
              disabled={currentPage === totalPages}
              onClick={() => setCurrentPage((page) => page + 1)}
            >
              Далее
            </button>

            <button
              type="button"
              className="btn-outline"
              disabled={currentPage === totalPages}
              onClick={() => setCurrentPage(totalPages)}
            >
              »
            </button>
          </div>
        </div>
      )}
    </>
  );
};
