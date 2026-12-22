#pragma once

namespace validation {
inline constexpr char kJsonSchemas[] = R"SCHEMA(
{
  "$schema": "http://json-schema.org/draft-07/schema#",
  "definitions": {
    "name": {
      "type": "string",
      "minLength": 1,
      "maxLength": 200
    },
    "quantity": {
      "type": "integer",
      "minimum": 1,
      "maximum": 100000
    },
    "productId": {
      "type": "integer",
      "minimum": 1,
      "maximum": 2147483647
    },
    "safeId": {
      "type": "integer",
      "minimum": 1,
      "maximum": 9007199254740991
    },
    "stock": {
      "type": "integer",
      "minimum": 0,
      "maximum": 9007199254740991
    },
    "status": {
      "type": "integer",
      "enum": [
        1,
        2,
        3
      ]
    },
    "nullableStatus": {
      "type": [
        "integer",
        "null"
      ],
      "enum": [
        1,
        2,
        3,
        null
      ]
    },
    "timestamp": {
      "type": "string",
      "minLength": 20,
      "maxLength": 27
    },
    "productCreate": {
      "type": "object",
      "properties": {
        "name": {
          "$ref": "#/definitions/name"
        }
      },
      "required": [
        "name"
      ],
      "additionalProperties": false
    },
    "operationCreate": {
      "type": "object",
      "properties": {
        "comment": {"type": "string", "minLength": 1, "maxLength": 500},
        "type": {
          "type": "string",
          "enum": [
            "income",
            "write_down",
            "moving",
            "приход",
            "расход",
            "перемещение"
          ]
        },
        "quantity": {
          "type": "integer", "minimum": 1, "maximum": 9007199254740991
        },
        "targetStatus": {
          "type": [
            "integer",
            "string",
            "null"
          ],
          "enum": [
            1,
            2,
            3,
            "на складе",
            "На складе",
            "выдано",
            "Выдано",
            "в резерве",
            "В резерве",
            null
          ]
        }
      },
      "required": [
        "type"
      ],
      "additionalProperties": false
    },
    "productQuery": {
      "type": "object",
      "properties": {
        "search": {
          "type": "string",
          "minLength": 0,
          "maxLength": 200
        },
        "sort": {
          "type": "string",
          "enum": [
            "",
            "name",
            "stock"
          ]
        }
      },
      "required": [],
      "additionalProperties": false
    },
    "operation": {
      "type": "object",
      "properties": {
        "comment": {"type": "string", "minLength": 1, "maxLength": 500},
        "id": {
          "$ref": "#/definitions/safeId"
        },
        "productId": {
          "$ref": "#/definitions/productId"
        },
        "productName": {
          "$ref": "#/definitions/name"
        },
        "name": {
          "$ref": "#/definitions/name"
        },
        "type": {
          "type": "string",
          "enum": [
            "income",
            "write_down",
            "moving"
          ]
        },
        "quantity": {
          "type": [
            "integer",
            "null"
          ],
          "minimum": 1,
          "maximum": 100000
        },
        "createdAt": {
          "$ref": "#/definitions/timestamp"
        },
        "date": {
          "$ref": "#/definitions/timestamp"
        },
        "status": {
          "$ref": "#/definitions/nullableStatus"
        },
        "statusId": {
          "$ref": "#/definitions/nullableStatus"
        },
        "resultStatus": {
          "$ref": "#/definitions/nullableStatus"
        },
        "previousStatus": {
          "$ref": "#/definitions/nullableStatus"
        },
        "fromStatus": {
          "$ref": "#/definitions/nullableStatus"
        },
        "toStatus": {
          "$ref": "#/definitions/nullableStatus"
        },
        "targetStatus": {
          "$ref": "#/definitions/nullableStatus"
        }
      },
      "required": [
        "id",
        "productId",
        "productName",
        "name",
        "type",
        "quantity",
        "createdAt",
        "date",
        "status",
        "statusId",
        "resultStatus",
        "previousStatus",
        "fromStatus",
        "toStatus",
        "targetStatus"
      ],
      "additionalProperties": false
    },
    "operationList": {
      "type": "array",
      "items": {
        "$ref": "#/definitions/operation"
      }
    },
    "product": {
      "type": "object",
      "properties": {
        "id": {
          "$ref": "#/definitions/productId"
        },
        "name": {
          "$ref": "#/definitions/name"
        },
        "status": {
          "$ref": "#/definitions/status"
        },
        "statusId": {
          "$ref": "#/definitions/status"
        },
        "stock": {
          "$ref": "#/definitions/stock"
        },
        "remains": {
          "$ref": "#/definitions/stock"
        },
        "createdAt": {
          "$ref": "#/definitions/timestamp"
        },
        "actions": {
          "type": "string",
          "enum": [
            ""
          ]
        }
      },
      "required": [
        "id",
        "name",
        "status",
        "statusId",
        "stock",
        "remains",
        "createdAt",
        "actions"
      ],
      "additionalProperties": false
    },
    "productWithOperations": {
      "type": "object",
      "properties": {
        "id": {
          "$ref": "#/definitions/productId"
        },
        "name": {
          "$ref": "#/definitions/name"
        },
        "status": {
          "$ref": "#/definitions/status"
        },
        "statusId": {
          "$ref": "#/definitions/status"
        },
        "stock": {
          "$ref": "#/definitions/stock"
        },
        "remains": {
          "$ref": "#/definitions/stock"
        },
        "createdAt": {
          "$ref": "#/definitions/timestamp"
        },
        "actions": {
          "type": "string",
          "enum": [
            ""
          ]
        },
        "operations": {
          "$ref": "#/definitions/operationList"
        }
      },
      "required": [
        "id",
        "name",
        "status",
        "statusId",
        "stock",
        "remains",
        "createdAt",
        "actions",
        "operations"
      ],
      "additionalProperties": false
    },
    "productList": {
      "type": "array",
      "items": {
        "$ref": "#/definitions/product"
      }
    },
    "statuses": {
      "type": "object",
      "properties": {
        "statuses": {
          "type": "array",
          "enum": [
            [
              1,
              2,
              3
            ]
          ],
          "items": {
            "$ref": "#/definitions/status"
          }
        }
      },
      "required": [
        "statuses"
      ],
      "additionalProperties": false
    },
    "importResult": {
      "type": "object",
      "properties": {
        "imported": {"type": "integer", "minimum": 1, "maximum": 1000},
        "created": {"type": "integer", "minimum": 0, "maximum": 1000},
        "updated": {"type": "integer", "minimum": 0, "maximum": 1000}
      },
      "required": ["imported", "created", "updated"],
      "additionalProperties": false
    },
    "error": {
      "type": "object",
      "properties": {
        "code": {
          "type": "string",
          "enum": [
            "validation_error",
            "not_found",
            "insufficient_stock",
            "comments_unavailable",
            "forbidden",
            "rate_limited",
            "internal_error"
          ]
        },
        "message": {
          "type": "string",
          "minLength": 1,
          "maxLength": 500
        },
        "fields": {
          "type": "array",
          "items": {
            "type": "object",
            "properties": {
              "field": {
                "type": "string",
                "minLength": 1,
                "maxLength": 500
              },
              "message": {
                "type": "string",
                "minLength": 1,
                "maxLength": 500
              }
            },
            "required": [
              "field",
              "message"
            ],
            "additionalProperties": false
          }
        }
      },
      "required": [
        "code",
        "message"
      ],
      "additionalProperties": false
    }
  }
}
)SCHEMA";
} 
