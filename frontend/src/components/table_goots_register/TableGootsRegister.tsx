import React from "react";

export type Goods = {
  id: number;
  name: string;
  status: string | number | null;
  remains: number;
  actions: string;
};

type Props = {
  data: Goods[];
  onProductClick: (id: number) => void;
};

const getStatusName = (status: string | number | null) => {
  switch (String(status ?? "").trim().toLowerCase()) {
    case "1":
    case "на складе":
      return "на складе";

    case "2":
    case "выдано":
      return "выдано";

    case "3":
    case "в резерве":
      return "в резерве";

    default:
      return status || "—";
  }
};

export const TableGootsRegister: React.FC<Props> = ({
  data,
  onProductClick,
}) => {
  return (
    <table>
      <thead>
        <tr>
          <th>ID</th>
          <th>Товар</th>
          <th>Статус</th>
          <th>Остаток</th>
        </tr>
      </thead>

      <tbody>
        {data.length === 0 ? (
          <tr>
            <td colSpan={4} className="empty-row">
              Товары не найдены
            </td>
          </tr>
        ) : (
          data.map((item) => (
            <tr key={item.id}>
              <td>{item.id}</td>

              <td>
                <button
                  type="button"
                  className="product-name-button"
                  onClick={() => onProductClick(item.id)}
                >
                  {item.name}
                </button>
              </td>

              <td>
                <span className="badge">
                  {getStatusName(item.status)}
                </span>
              </td>

              <td className="num">
                {item.remains ?? 0}
              </td>
            </tr>
          ))
        )}
      </tbody>
    </table>
  );
};
