import React from "react";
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
            <td colSpan={6} className="empty-row">Операций пока нет</td>
          </tr>
        ) : (
          data.slice(0, 100).map((item) => {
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
  );
};