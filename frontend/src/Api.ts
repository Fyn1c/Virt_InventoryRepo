import {type Goods} from "./components/table_goots_register/TableGootsRegister";
import {type Jornals} from "./components/jornal/Jornal";
const API_URL = "http://localhost:3000/api";



export interface StatusesResponse {
  statuses: string[];
}

// Общая обработка HTTP-ответов
async function request<T>(
  url: string,
  options?: RequestInit
): Promise<T> {
  const response = await fetch(url, options);

  if (!response.ok) {
    const message = await response.text();
    throw new Error(
      message || `Ошибка сервера: ${response.status}`
    );
  }

  if (response.status === 204) {
    return undefined as T;
  }

  return response.json() as Promise<T>;
}

// 1. Получение списка товаров
export async function getProducts(
  search: string = ""
): Promise<Goods[]> {
  const params = new URLSearchParams();

  if (search.trim()) {
    params.set("search", search.trim());
  }

  return request<Goods[]>(
    `${API_URL}/products?${params.toString()}`
  );
}

// 2. Создание нового товара
export async function createProduct(
  name: string
): Promise<Goods> {
  return request<Goods>(`${API_URL}/products`, {
    method: "POST",
    headers: {
      "Content-Type": "application/json",
    },
    body: JSON.stringify({ name }),
  });
}

// 3. Получение одного товара вместе с операциями
export async function getProduct(
  id: number
): Promise<Goods & { operations: Jornals[] }> {
  return request(`${API_URL}/products/${id}`);
}

// 4. Удаление товара
export async function deleteProduct(
  id: number
): Promise<void> {
  return request<void>(`${API_URL}/products/${id}`, {
    method: "DELETE",
  });
}

// 5. Создание операции: приход, списание или перемещение
export async function createOperation(
  productId: number,
  data: {
    type: string;
    quantity: number;
    targetStatus?: string;
  }
): Promise<Jornals> {
  return request<Jornals>(
    `${API_URL}/products/${productId}/operations`,
    {
      method: "POST",
      headers: {
        "Content-Type": "application/json",
      },
      body: JSON.stringify(data),
    }
  );
}

// 6. Получение журнала операций
export async function getOperations(): Promise<Jornals[]> {
  return request<Jornals[]>(`${API_URL}/operations`);
}

// 7. Получение списка статусов
export async function getStatuses(): Promise<StatusesResponse> {
  return request<StatusesResponse>(`${API_URL}/statuses`);
}

// 8. Удобная функция для прихода
export async function createEntrance(
  productId: number,
  quantity: number
): Promise<Jornals> {
  return createOperation(productId, {
    type: "income",
    quantity,
  });
}

// 9. Удобная функция для списания
export async function createWriteDown(
  productId: number,
  quantity: number
): Promise<Jornals> {
  return createOperation(productId, {
    type: "write_down",
    quantity,
  });
}

// 10. Удобная функция для перемещения
export async function createMoving(
  productId: number,
  quantity: number,
  targetStatus: string
): Promise<Jornals> {
  return createOperation(productId, {
    type: "moving",
    quantity,
    targetStatus,
  });
}
