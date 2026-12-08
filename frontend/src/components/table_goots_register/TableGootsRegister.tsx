import React from "react";

export type Goods = {
  id: number;
  name: string;
  status: string;
  remains: number;
  actions: string;
};

type Props = {
  data: Goods[];
  onProductClick: (id: number) => void;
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
          <th>Действие</th>
        </tr>
      </thead>

      <tbody>
        {data.length === 0 ? (
          <tr>
            <td colSpan={5} className="empty-row">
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
                {item.status ? (
                  <span className="badge">{item.status}</span>
                ) : "—"}
              </td>

              <td className="num">
                {item.remains ?? 0}
              </td>

              <td>{item.actions || "—"}</td>
            </tr>
          ))
        )}
      </tbody>
    </table>
  );
};
