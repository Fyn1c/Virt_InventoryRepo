import type { Goods } from "./components/table_goots_register/TableGootsRegister";
import type { Jornals } from "./components/jornal/Jornal";

const API_URL = "/api";

export interface StatusesResponse {
  statuses: string[];
}

async function request<T>(
  url: string,
  options?: RequestInit
): Promise<T> {
  const response = await fetch(url, options);

  if (!response.ok) {
    const message = await response.text();
    throw new Error(message || `Ошибка сервера: ${response.status}`);
  }

  if (response.status === 204) {
    return undefined as T;
  }

  return response.json() as Promise<T>;
}

// Получить товары
export async function getProducts(
  search = ""
): Promise<Goods[]> {
  const params = new URLSearchParams();

  if (search.trim()) {
    params.set("search", search.trim());
  }

  return request<Goods[]>(
    `${API_URL}/products?${params.toString()}`
  );
}

// Создать товар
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

// Получить товар с операциями
export async function getProduct(
  id: number
): Promise<Goods & { operations: Jornals[] }> {
  return request<Goods & { operations: Jornals[] }>(
    `${API_URL}/products/${id}`
  );
}

// Удалить товар
export async function deleteProduct(id: number): Promise<void> {
  return request<void>(`${API_URL}/products/${id}`, {
    method: "DELETE",
  });
}

// Создать операцию
export async function createOperation(
  productId: number,
  data: {
    type: string;
    quantity: number;
    targetStatus?: number;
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

// Получить журнал операций
export async function getOperations(): Promise<Jornals[]> {
  return request<Jornals[]>(`${API_URL}/operations`);
}

// Получить доступные статусы
export async function getStatuses(): Promise<StatusesResponse> {
  return request<StatusesResponse>(`${API_URL}/statuses`);
}

// Приход
export async function createEntrance(
  productId: number,
  quantity: number
): Promise<Jornals> {
  return createOperation(productId, {
    type: "income",
    quantity,
  });
}

// Списание
export async function createWriteDown(
  productId: number,
  quantity: number
): Promise<Jornals> {
  return createOperation(productId, {
    type: "write_down",
    quantity,
  });
}

// Перемещение
export async function createMoving(
  productId: number,
  quantity: number,
  targetStatus: number
): Promise<Jornals> {
  return createOperation(productId, {
    type: "moving",
    quantity,
    targetStatus,
  });
}

export async function downloadOperationsCsv(url: string) {
  const response = await fetch(url);

  if (!response.ok) {
    const message = await response.text();
    throw new Error(
      message || `Ошибка экспорта: ${response.status}`
    );
  }

  const blob = await response.blob();

  const downloadUrl = window.URL.createObjectURL(blob);
  const link = document.createElement("a");

  link.href = downloadUrl;
  link.download = "operations.csv";

  document.body.appendChild(link);
  link.click();
  link.remove();

  setTimeout(() => {
    window.URL.revokeObjectURL(downloadUrl);
  }, 1000);
}